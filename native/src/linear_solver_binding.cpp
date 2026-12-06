#include "linear_solver_binding.hpp"
#include "native_class_builder.hpp"

namespace abc {
bool is_linear_solver_name(std::string_view name){return name=="solve" || name=="solvespd" || name=="solveridge" || name=="solveauto" || name=="solveleastsquaresqr";}
std::map<std::string,std::size_t> make_linear_solver_binding(hir::Module& module,LinearSolverTypes types,SourceLocation at){
    if(module.routines.size()+8>256 || module.locals.size()+165>4096)
        throw Error("E_LIMIT",at,"Linear solver helper limit exceeded","Превышен лимит помощников решателя линейных систем");
    NativeClassBuilder b{module,at,types.matrix,types.matrix_data,Type::invalid,0,0};b.prefix="linearalgebraml";
    using Expr=NativeExpr;using Statements=std::vector<hir::Stmt>;
    const auto list=[](auto... items){Statements out;(out.push_back(std::move(items)),...);return out;};
    const auto args=[](auto... items){std::vector<Expr> out;(out.push_back(std::move(items)),...);return out;};
    const auto block=[&](Statements statements){hir::Stmt out;out.location=at;out.statements=std::move(statements);return out;};
    const auto when=[&](Expr condition,Statements body){hir::Stmt out;out.kind=hir::StmtKind::conditional;out.location=at;out.expression=std::move(condition);out.body=std::make_unique<hir::Stmt>(block(std::move(body)));return out;};
    const auto loop=[&](std::size_t position,Expr first,Expr end,Statements body){body.push_back(b.assign(b.read(position),b.binary("+",b.read(position),b.integer(1),Type::integer)));return block(list(b.assign(b.read(position),std::move(first)),b.loop(position,std::move(end),std::move(body))));};
    const auto number=[&](double value){return b.literal(Type::real,value);};
    const auto subtract=[&](Expr left,Expr right){return b.binary("-",std::move(left),std::move(right),Type::real);};
    const auto multiply=[&](Expr left,Expr right){return b.binary("*",std::move(left),std::move(right),Type::real);};
    const auto divide=[&](Expr left,Expr right){return b.binary("/",std::move(left),std::move(right),Type::real);};
    const auto dimension=[&](std::size_t object,unsigned axis){auto out=b.node(hir::ExprKind::array_query,Type::integer);out->left=b.data(object);out->right=b.integer(static_cast<std::int32_t>(axis));out->local=static_cast<unsigned>(ArrayQuery::length);return out;};
    const auto cell=[&](std::size_t object,Expr row,Expr column){auto out=b.index(b.data(object),std::move(row));out->arguments.push_back(std::move(column));return out;};
    const auto vector_data=[&](std::size_t object){auto out=b.node(hir::ExprKind::field,types.reals);out->left=b.read(object);out->local=0;return out;};
    const auto vector_cell=[&](std::size_t object,Expr index){return b.index(vector_data(object),std::move(index));};
    const auto call=[&](std::size_t id,Type output,auto... items){auto out=b.node(hir::ExprKind::user_call,output);out->local=id;out->arguments=args(std::move(items)...);return out;};
    const auto allocate_vector=[&](Expr length){auto out=b.node(hir::ExprKind::class_construct,types.vector);out->local=types.vector_constructor;out->arguments=args(std::move(length));return out;};

    // A nil result represents the source's private MLNotSPD failure. Other
    // runtime failures propagate; callers choose diagnosis or LU fallback.
    auto cholesky=b.routine("cholesky.attempt",types.matrix,{{types.matrix,"A"}},false);
    const auto a=cholesky.signature.parameters[0].local,n=b.local(cholesky,Type::integer),l=b.local(cholesky,types.matrix);
    const auto i=b.local(cholesky,Type::integer),j=b.local(cholesky,Type::integer),k=b.local(cholesky,Type::integer),sum=b.local(cholesky,Type::real);
    cholesky.body.statements.push_back(b.call(b.builtin("$matrix_cholesky_square",args(dimension(a,0),dimension(a,1)))));
    cholesky.body.statements.push_back(b.assign(b.read(n),dimension(a,0)));
    auto matrix=b.node(hir::ExprKind::class_construct,types.matrix);matrix->local=types.matrix_constructor;matrix->arguments=args(b.read(n),b.read(n));
    cholesky.body.statements.push_back(b.assign(b.read(l),std::move(matrix)));
    auto products=loop(k,b.integer(0),b.read(j),list(b.assign(b.read(sum),subtract(b.read(sum),multiply(cell(l,b.read(i),b.read(k)),cell(l,b.read(j),b.read(k)))))));
    auto cholesky_diagonal=list(when(b.binary("<=",b.read(sum),number(0),Type::boolean),list(b.returned(b.node(hir::ExprKind::default_value,types.matrix)))),
        b.assign(cell(l,b.read(i),b.read(j)),b.builtin("sqrt",args(b.read(sum)))));
    hir::Stmt pivot=when(b.binary("=",b.read(i),b.read(j),Type::boolean),std::move(cholesky_diagonal));
    pivot.alternative=std::make_unique<hir::Stmt>(b.assign(cell(l,b.read(i),b.read(j)),divide(b.read(sum),cell(l,b.read(j),b.read(j)))));
    auto cholesky_columns=loop(j,b.integer(0),b.binary("+",b.read(i),b.integer(1),Type::integer),list(b.assign(b.read(sum),cell(a,b.read(i),b.read(j))),std::move(products),std::move(pivot)));
    cholesky.body.statements.push_back(loop(i,b.integer(0),b.read(n),list(std::move(cholesky_columns))));
    cholesky.body.statements.push_back(b.returned(b.read(l)));const auto cholesky_id=b.add(std::move(cholesky));

    std::size_t lower_id=0,upper_id=0;
    for(bool upper:{false,true}){
        auto routine=b.routine(upper ? "solve.upper" : "solve.lower",types.vector,{{types.matrix,upper ? "U" : "L"},{types.vector,"b"}},false);
        const auto matrix_arg=routine.signature.parameters[0].local,rhs=routine.signature.parameters[1].local;
        const auto count=b.local(routine,Type::integer),output=b.local(routine,types.vector),row=b.local(routine,Type::integer),column=b.local(routine,Type::integer),total=b.local(routine,Type::real);
        routine.body.statements.push_back(b.assign(b.read(count),dimension(matrix_arg,0)));
        routine.body.statements.push_back(b.assign(b.read(output),allocate_vector(b.read(count))));
        auto terms=loop(column,upper ? b.binary("+",b.read(row),b.integer(1),Type::integer) : b.integer(0),upper ? b.read(count) : b.read(row),list(
            b.assign(b.read(total),subtract(b.read(total),multiply(cell(matrix_arg,b.read(row),b.read(column)),vector_cell(output,b.read(column)))))));
        auto rows=list(b.assign(b.read(total),vector_cell(rhs,b.read(row))),std::move(terms),
            b.assign(vector_cell(output,b.read(row)),divide(b.read(total),cell(matrix_arg,b.read(row),b.read(row)))));
        if(upper){
            routine.body.statements.push_back(b.assign(b.read(row),b.binary("-",b.read(count),b.integer(1),Type::integer)));
            rows.push_back(b.assign(b.read(row),b.binary("-",b.read(row),b.integer(1),Type::integer)));
            hir::Stmt reverse;reverse.kind=hir::StmtKind::loop;reverse.location=at;reverse.expression=b.binary(">=",b.read(row),b.integer(0),Type::boolean);reverse.body=std::make_unique<hir::Stmt>(block(std::move(rows)));
            routine.body.statements.push_back(std::move(reverse));
        }else routine.body.statements.push_back(loop(row,b.integer(0),b.read(count),std::move(rows)));
        routine.body.statements.push_back(b.returned(b.read(output)));(upper ? upper_id : lower_id)=b.add(std::move(routine));
    }

    auto solve=b.routine("solvespd",types.vector,{{types.matrix,"A"},{types.vector,"b"}},false);
    const auto input=solve.signature.parameters[0].local,rhs=solve.signature.parameters[1].local;
    const auto factor=b.local(solve,types.matrix),intermediate=b.local(solve,types.vector);
    solve.body.statements.push_back(b.call(b.builtin("$matrix_square",args(dimension(input,0),dimension(input,1)))));
    solve.body.statements.push_back(b.call(b.builtin("$matrix_solver_lengths",args(b.length(vector_data(rhs)),dimension(input,0)))));
    solve.body.statements.push_back(when(b.binary("=",call(types.is_symmetric,Type::boolean,b.read(input),number(1e-12)),b.literal(Type::boolean,false),Type::boolean),list(b.call(b.builtin("$matrix_solver_not_spd")))));
    solve.body.statements.push_back(b.assign(b.read(factor),call(cholesky_id,types.matrix,b.read(input))));
    solve.body.statements.push_back(when(b.binary("=",b.read(factor),b.node(hir::ExprKind::default_value,types.matrix),Type::boolean),list(b.call(b.builtin("$matrix_cholesky_not_spd")))));
    solve.body.statements.push_back(b.assign(b.read(intermediate),call(lower_id,types.vector,b.read(factor),b.read(rhs))));
    solve.body.statements.push_back(b.returned(call(upper_id,types.vector,call(types.transpose,types.matrix,b.read(factor)),b.read(intermediate))));
    std::size_t solve_id;
    {
        auto routine=b.routine("solve",types.vector,{{types.matrix,"A"},{types.vector,"b"}},false);
        const auto input=routine.signature.parameters[0].local,rhs=routine.signature.parameters[1].local;
        const auto count=b.local(routine,Type::integer),lu=b.local(routine,types.matrix),permutation=b.local(routine,types.indices);
        const auto row=b.local(routine,Type::integer),column=b.local(routine,Type::integer),pivot=b.local(routine,Type::integer);
        const auto max_row=b.local(routine,Type::integer),max_value=b.local(routine,Type::real),temporary=b.local(routine,Type::real),temporary_index=b.local(routine,Type::integer);
        const auto permuted=b.local(routine,types.vector),intermediate=b.local(routine,types.vector),total=b.local(routine,Type::real);
        const auto index=[&](Expr position){auto out=b.node(hir::ExprKind::index,Type::integer);out->left=b.read(permutation);out->right=std::move(position);return out;};
        const auto absolute=[&](Expr value){return b.builtin("abs",args(std::move(value)));};
        routine.body.statements.push_back(b.call(b.builtin("$matrix_square",args(dimension(input,0),dimension(input,1)))));
        routine.body.statements.push_back(b.call(b.builtin("$matrix_solver_lengths",args(b.length(vector_data(rhs)),dimension(input,0)))));
        // LUDecompose repeats the square check before cloning the input.
        routine.body.statements.push_back(b.call(b.builtin("$matrix_square",args(dimension(input,0),dimension(input,1)))));
        routine.body.statements.push_back(b.assign(b.read(count),dimension(input,0)));
        routine.body.statements.push_back(b.assign(b.read(lu),call(types.clone,types.matrix,b.read(input))));
        auto allocated=b.node(hir::ExprKind::array_new,types.indices);allocated->arguments=args(b.read(count));
        routine.body.statements.push_back(b.assign(b.read(permutation),std::move(allocated)));
        routine.body.statements.push_back(loop(row,b.integer(0),b.read(count),list(b.assign(index(b.read(row)),b.read(row)))));
        auto candidates=loop(row,b.binary("+",b.read(pivot),b.integer(1),Type::integer),b.read(count),list(
            when(b.binary(">",absolute(cell(lu,b.read(row),b.read(pivot))),b.read(max_value),Type::boolean),list(
                b.assign(b.read(max_value),absolute(cell(lu,b.read(row),b.read(pivot)))),b.assign(b.read(max_row),b.read(row))))));
        auto swap_row=loop(column,b.integer(0),b.read(count),list(
            b.assign(b.read(temporary),cell(lu,b.read(pivot),b.read(column))),
            b.assign(cell(lu,b.read(pivot),b.read(column)),cell(lu,b.read(max_row),b.read(column))),
            b.assign(cell(lu,b.read(max_row),b.read(column)),b.read(temporary))));
        auto swap=when(b.binary("<>",b.read(max_row),b.read(pivot),Type::boolean),list(std::move(swap_row),
            b.assign(b.read(temporary_index),index(b.read(pivot))),b.assign(index(b.read(pivot)),index(b.read(max_row))),b.assign(index(b.read(max_row)),b.read(temporary_index))));
        auto update_columns=loop(column,b.binary("+",b.read(pivot),b.integer(1),Type::integer),b.read(count),list(
            b.assign(cell(lu,b.read(row),b.read(column)),subtract(cell(lu,b.read(row),b.read(column)),multiply(cell(lu,b.read(row),b.read(pivot)),cell(lu,b.read(pivot),b.read(column)))))));
        auto update_rows=loop(row,b.binary("+",b.read(pivot),b.integer(1),Type::integer),b.read(count),list(
            b.assign(cell(lu,b.read(row),b.read(pivot)),divide(cell(lu,b.read(row),b.read(pivot)),cell(lu,b.read(pivot),b.read(pivot)))),std::move(update_columns)));
        auto pivots=list(b.assign(b.read(max_row),b.read(pivot)),b.assign(b.read(max_value),absolute(cell(lu,b.read(pivot),b.read(pivot)))),std::move(candidates),
            when(b.binary("=",b.read(max_value),number(0),Type::boolean),list(b.call(b.builtin("$matrix_solver_singular")))),
            when(b.binary("<=",absolute(cell(lu,b.read(max_row),b.read(pivot))),multiply(number(1e-12),b.read(max_value)),Type::boolean),list(b.call(b.builtin("$matrix_solver_singular")))),
            std::move(swap),std::move(update_rows));
        routine.body.statements.push_back(loop(pivot,b.integer(0),b.read(count),std::move(pivots)));
        routine.body.statements.push_back(b.assign(b.read(permuted),allocate_vector(b.length(vector_data(rhs)))));
        routine.body.statements.push_back(loop(row,b.integer(0),b.length(vector_data(rhs)),list(b.assign(vector_cell(permuted,b.read(row)),vector_cell(rhs,index(b.read(row)))))));
        routine.body.statements.push_back(b.assign(b.read(intermediate),allocate_vector(dimension(lu,0))));
        auto terms=loop(column,b.integer(0),b.read(row),list(b.assign(b.read(total),subtract(b.read(total),multiply(cell(lu,b.read(row),b.read(column)),vector_cell(intermediate,b.read(column)))))));
        routine.body.statements.push_back(loop(row,b.integer(0),dimension(lu,0),list(b.assign(b.read(total),vector_cell(permuted,b.read(row))),std::move(terms),b.assign(vector_cell(intermediate,b.read(row)),b.read(total)))));
        routine.body.statements.push_back(b.returned(call(upper_id,types.vector,b.read(lu),b.read(intermediate))));
        solve_id=b.add(std::move(routine));
    }

    const auto spd_id=b.add(std::move(solve));
    auto ridge=b.routine("solveridge",types.vector,{{types.matrix,"A"},{types.vector,"b"},{Type::real,"lambda"}},false);
    ridge.signature.parameters[2].reflected_default=std::make_shared<const Value>(0.0);
    const auto source=ridge.signature.parameters[0].local,target=ridge.signature.parameters[1].local,lambda=ridge.signature.parameters[2].local;
    const auto rows=b.local(ridge,Type::integer),columns=b.local(ridge,Type::integer),normal=b.local(ridge,types.matrix),projected=b.local(ridge,types.vector);
    const auto row=b.local(ridge,Type::integer),column=b.local(ridge,Type::integer),term=b.local(ridge,Type::integer),total=b.local(ridge,Type::real);
    const auto add=[&](Expr left,Expr right){return b.binary("+",std::move(left),std::move(right),Type::real);};
    // The source validates lambda before touching either input object.
    ridge.body.statements.push_back(when(b.binary("<",b.read(lambda),number(0),Type::boolean),list(b.call(b.builtin("$matrix_solver_lambda")))));
    ridge.body.statements.push_back(b.assign(b.read(rows),dimension(source,0)));
    ridge.body.statements.push_back(b.assign(b.read(columns),dimension(source,1)));
    ridge.body.statements.push_back(b.call(b.builtin("$matrix_solver_lengths",args(b.length(vector_data(target)),b.read(rows)))));
    auto normal_matrix=b.node(hir::ExprKind::class_construct,types.matrix);normal_matrix->local=types.matrix_constructor;normal_matrix->arguments=args(b.read(columns),b.read(columns));
    ridge.body.statements.push_back(b.assign(b.read(normal),std::move(normal_matrix)));
    auto normal_terms=loop(term,b.integer(0),b.read(rows),list(b.assign(b.read(total),add(b.read(total),multiply(cell(source,b.read(term),b.read(row)),cell(source,b.read(term),b.read(column)))))));
    auto normal_columns=loop(column,b.integer(0),b.read(columns),list(b.assign(b.read(total),number(0)),std::move(normal_terms),b.assign(cell(normal,b.read(row),b.read(column)),b.read(total))));
    ridge.body.statements.push_back(loop(row,b.integer(0),b.read(columns),list(std::move(normal_columns))));
    auto diagonal=loop(row,b.integer(0),b.read(columns),list(b.assign(cell(normal,b.read(row),b.read(row)),add(cell(normal,b.read(row),b.read(row)),b.read(lambda)))));
    ridge.body.statements.push_back(when(b.binary("<>",b.read(lambda),number(0),Type::boolean),list(std::move(diagonal))));
    ridge.body.statements.push_back(b.assign(b.read(projected),allocate_vector(b.read(columns))));
    auto rhs_terms=loop(term,b.integer(0),b.read(rows),list(b.assign(b.read(total),add(b.read(total),multiply(cell(source,b.read(term),b.read(row)),vector_cell(target,b.read(term)))))));
    ridge.body.statements.push_back(loop(row,b.integer(0),b.read(columns),list(b.assign(b.read(total),number(0)),std::move(rhs_terms),b.assign(vector_cell(projected,b.read(row)),b.read(total)))));
    ridge.body.statements.push_back(b.returned(call(spd_id,types.vector,b.read(normal),b.read(projected))));
    const auto ridge_id=b.add(std::move(ridge));
    auto automatic=b.routine("solveauto",types.vector,{{types.matrix,"A"},{types.vector,"b"}},false);
    const auto auto_input=automatic.signature.parameters[0].local,auto_rhs=automatic.signature.parameters[1].local;
    const auto auto_factor=b.local(automatic,types.matrix),auto_intermediate=b.local(automatic,types.vector);
    automatic.body.statements.push_back(b.call(b.builtin("$matrix_square",args(dimension(auto_input,0),dimension(auto_input,1)))));
    automatic.body.statements.push_back(b.call(b.builtin("$matrix_solver_lengths",args(b.length(vector_data(auto_rhs)),dimension(auto_input,0)))));
    auto fallback=[&]{return b.returned(call(solve_id,types.vector,b.read(auto_input),b.read(auto_rhs)));};
    automatic.body.statements.push_back(when(b.binary("=",call(types.is_symmetric,Type::boolean,b.read(auto_input),number(1e-12)),b.literal(Type::boolean,false),Type::boolean),list(fallback())));
    automatic.body.statements.push_back(b.assign(b.read(auto_factor),call(cholesky_id,types.matrix,b.read(auto_input))));
    automatic.body.statements.push_back(when(b.binary("=",b.read(auto_factor),b.node(hir::ExprKind::default_value,types.matrix),Type::boolean),list(fallback())));
    automatic.body.statements.push_back(b.assign(b.read(auto_intermediate),call(lower_id,types.vector,b.read(auto_factor),b.read(auto_rhs))));
    automatic.body.statements.push_back(b.returned(call(upper_id,types.vector,call(types.transpose,types.matrix,b.read(auto_factor)),b.read(auto_intermediate))));
    const auto auto_id=b.add(std::move(automatic));
    auto qr=b.routine("solveleastsquaresqr",types.vector,{{types.matrix,"A"},{types.vector,"b"}},false);
    const auto qr_input=qr.signature.parameters[0].local,qr_rhs=qr.signature.parameters[1].local;
    const auto qr_local=[&](Type type,const char* name){return b.local(qr,type,name);};
    const auto qr_rows=qr_local(Type::integer,"$m"),qr_columns=qr_local(Type::integer,"$n");
    const auto qr_matrix=qr_local(types.matrix,"$R"),qr_y=qr_local(types.vector,"$y"),qr_output=qr_local(types.vector,"$x");
    const auto qr_step=qr_local(Type::integer,"$next"),qr_k=qr_local(Type::integer,"$k"),qr_i=qr_local(Type::integer,"$i"),qr_j=qr_local(Type::integer,"$j");
    const auto qr_norm=qr_local(Type::real,"$normx"),qr_vnorm=qr_local(Type::real,"$vnorm2"),qr_beta=qr_local(Type::real,"$beta"),qr_dot=qr_local(Type::real,"$s"),qr_sy=qr_local(Type::real,"$sy"),qr_sum=qr_local(Type::real,"$sum");
    const auto qr_continue=[&]{hir::Stmt out;out.kind=hir::StmtKind::continue_stmt;out.location=at;return out;};
    qr.body.statements.push_back(b.call(b.builtin("$ml_vector_lengths",args(dimension(qr_input,0),b.length(vector_data(qr_rhs))))));
    qr.body.statements.push_back(b.assign(b.read(qr_rows),dimension(qr_input,0)));
    qr.body.statements.push_back(b.assign(b.read(qr_columns),dimension(qr_input,1)));
    qr.body.statements.push_back(when(b.binary("<",b.read(qr_rows),b.read(qr_columns),Type::boolean),list(b.call(b.builtin("$matrix_qr_shape")))));
    qr.body.statements.push_back(b.assign(b.read(qr_matrix),call(types.clone,types.matrix,b.read(qr_input))));
    qr.body.statements.push_back(b.assign(b.read(qr_y),call(types.vector_clone,types.vector,b.read(qr_rhs))));
    qr.body.statements.push_back(b.assign(b.read(qr_step),b.integer(0)));
    // Increment before either source continue, retaining the current column.
    auto qr_steps=list(b.assign(b.read(qr_k),b.read(qr_step)),b.assign(b.read(qr_step),b.binary("+",b.read(qr_step),b.integer(1),Type::integer)),b.assign(b.read(qr_norm),number(0)));
    qr_steps.push_back(loop(qr_i,b.read(qr_k),b.read(qr_rows),list(b.assign(b.read(qr_norm),add(b.read(qr_norm),multiply(cell(qr_matrix,b.read(qr_i),b.read(qr_k)),cell(qr_matrix,b.read(qr_i),b.read(qr_k))))))));
    qr_steps.push_back(b.assign(b.read(qr_norm),b.builtin("sqrt",args(b.read(qr_norm)))));
    qr_steps.push_back(when(b.binary("=",b.read(qr_norm),number(0),Type::boolean),list(qr_continue())));
    auto negative_norm=b.node(hir::ExprKind::unary,Type::real);negative_norm->operation="-";negative_norm->left=b.read(qr_norm);
    qr_steps.push_back(when(b.binary(">=",cell(qr_matrix,b.read(qr_k),b.read(qr_k)),number(0),Type::boolean),list(b.assign(b.read(qr_norm),std::move(negative_norm)))));
    qr_steps.push_back(b.assign(cell(qr_matrix,b.read(qr_k),b.read(qr_k)),subtract(cell(qr_matrix,b.read(qr_k),b.read(qr_k)),b.read(qr_norm))));
    qr_steps.push_back(b.assign(b.read(qr_vnorm),number(0)));
    qr_steps.push_back(loop(qr_i,b.read(qr_k),b.read(qr_rows),list(b.assign(b.read(qr_vnorm),add(b.read(qr_vnorm),multiply(cell(qr_matrix,b.read(qr_i),b.read(qr_k)),cell(qr_matrix,b.read(qr_i),b.read(qr_k))))))));
    qr_steps.push_back(when(b.binary("<",b.read(qr_vnorm),number(1e-12),Type::boolean),list(qr_continue())));
    qr_steps.push_back(b.assign(b.read(qr_beta),divide(number(2),b.read(qr_vnorm))));
    auto qr_column_dot=loop(qr_i,b.read(qr_k),b.read(qr_rows),list(b.assign(b.read(qr_dot),add(b.read(qr_dot),multiply(cell(qr_matrix,b.read(qr_i),b.read(qr_k)),cell(qr_matrix,b.read(qr_i),b.read(qr_j)))))));
    auto qr_column_update=loop(qr_i,b.read(qr_k),b.read(qr_rows),list(b.assign(cell(qr_matrix,b.read(qr_i),b.read(qr_j)),subtract(cell(qr_matrix,b.read(qr_i),b.read(qr_j)),multiply(b.read(qr_dot),cell(qr_matrix,b.read(qr_i),b.read(qr_k)))))));
    qr_steps.push_back(loop(qr_j,b.binary("+",b.read(qr_k),b.integer(1),Type::integer),b.read(qr_columns),list(b.assign(b.read(qr_dot),number(0)),std::move(qr_column_dot),b.assign(b.read(qr_dot),multiply(b.read(qr_dot),b.read(qr_beta))),std::move(qr_column_update))));
    qr_steps.push_back(b.assign(b.read(qr_sy),number(0)));
    qr_steps.push_back(loop(qr_i,b.read(qr_k),b.read(qr_rows),list(b.assign(b.read(qr_sy),add(b.read(qr_sy),multiply(cell(qr_matrix,b.read(qr_i),b.read(qr_k)),vector_cell(qr_y,b.read(qr_i))))))));
    qr_steps.push_back(b.assign(b.read(qr_sy),multiply(b.read(qr_sy),b.read(qr_beta))));
    qr_steps.push_back(loop(qr_i,b.read(qr_k),b.read(qr_rows),list(b.assign(vector_cell(qr_y,b.read(qr_i)),subtract(vector_cell(qr_y,b.read(qr_i)),multiply(b.read(qr_sy),cell(qr_matrix,b.read(qr_i),b.read(qr_k))))))));
    qr_steps.push_back(b.assign(cell(qr_matrix,b.read(qr_k),b.read(qr_k)),b.read(qr_norm)));
    qr_steps.push_back(loop(qr_i,b.binary("+",b.read(qr_k),b.integer(1),Type::integer),b.read(qr_rows),list(b.assign(cell(qr_matrix,b.read(qr_i),b.read(qr_k)),number(0)))));
    qr.body.statements.push_back(b.loop(qr_step,b.read(qr_columns),std::move(qr_steps)));
    qr.body.statements.push_back(b.assign(b.read(qr_output),allocate_vector(b.read(qr_columns))));
    qr.body.statements.push_back(b.assign(b.read(qr_i),b.binary("-",b.read(qr_columns),b.integer(1),Type::integer)));
    auto qr_back_terms=loop(qr_j,b.binary("+",b.read(qr_i),b.integer(1),Type::integer),b.read(qr_columns),list(b.assign(b.read(qr_sum),subtract(b.read(qr_sum),multiply(cell(qr_matrix,b.read(qr_i),b.read(qr_j)),vector_cell(qr_output,b.read(qr_j)))))));
    auto qr_back=list(b.assign(b.read(qr_sum),vector_cell(qr_y,b.read(qr_i))),std::move(qr_back_terms),
        when(b.binary("<",b.builtin("abs",args(cell(qr_matrix,b.read(qr_i),b.read(qr_i)))),number(1e-14),Type::boolean),list(b.call(b.builtin("$matrix_qr_singular")))),
        b.assign(vector_cell(qr_output,b.read(qr_i)),divide(b.read(qr_sum),cell(qr_matrix,b.read(qr_i),b.read(qr_i)))),
        b.assign(b.read(qr_i),b.binary("-",b.read(qr_i),b.integer(1),Type::integer)));
    hir::Stmt qr_reverse;qr_reverse.kind=hir::StmtKind::loop;qr_reverse.location=at;qr_reverse.expression=b.binary(">=",b.read(qr_i),b.integer(0),Type::boolean);qr_reverse.body=std::make_unique<hir::Stmt>(block(std::move(qr_back)));
    qr.body.statements.push_back(std::move(qr_reverse));qr.body.statements.push_back(b.returned(b.read(qr_output)));
    return {{"solvespd",spd_id},{"solve",solve_id},{"solveridge",ridge_id},{"solveauto",auto_id},{"solveleastsquaresqr",b.add(std::move(qr))}};
}
}
