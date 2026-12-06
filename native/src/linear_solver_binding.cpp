#include "linear_solver_binding.hpp"
#include "native_class_builder.hpp"

namespace abc {
std::map<std::string,std::size_t> make_linear_solver_binding(hir::Module& module,LinearSolverTypes types,SourceLocation at){
    if(module.routines.size()+4>256 || module.locals.size()+40>4096)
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

    auto cholesky=b.routine("cholesky",types.matrix,{{types.matrix,"A"}},false);
    const auto a=cholesky.signature.parameters[0].local,n=b.local(cholesky,Type::integer),l=b.local(cholesky,types.matrix);
    const auto i=b.local(cholesky,Type::integer),j=b.local(cholesky,Type::integer),k=b.local(cholesky,Type::integer),sum=b.local(cholesky,Type::real);
    cholesky.body.statements.push_back(b.call(b.builtin("$matrix_cholesky_square",args(dimension(a,0),dimension(a,1)))));
    cholesky.body.statements.push_back(b.assign(b.read(n),dimension(a,0)));
    auto matrix=b.node(hir::ExprKind::class_construct,types.matrix);matrix->local=types.matrix_constructor;matrix->arguments=args(b.read(n),b.read(n));
    cholesky.body.statements.push_back(b.assign(b.read(l),std::move(matrix)));
    auto products=loop(k,b.integer(0),b.read(j),list(b.assign(b.read(sum),subtract(b.read(sum),multiply(cell(l,b.read(i),b.read(k)),cell(l,b.read(j),b.read(k)))))));
    auto diagonal=list(when(b.binary("<=",b.read(sum),number(0),Type::boolean),list(b.call(b.builtin("$matrix_cholesky_not_spd")))),
        b.assign(cell(l,b.read(i),b.read(j)),b.builtin("sqrt",args(b.read(sum)))));
    hir::Stmt pivot=when(b.binary("=",b.read(i),b.read(j),Type::boolean),std::move(diagonal));
    pivot.alternative=std::make_unique<hir::Stmt>(b.assign(cell(l,b.read(i),b.read(j)),divide(b.read(sum),cell(l,b.read(j),b.read(j)))));
    auto columns=loop(j,b.integer(0),b.binary("+",b.read(i),b.integer(1),Type::integer),list(b.assign(b.read(sum),cell(a,b.read(i),b.read(j))),std::move(products),std::move(pivot)));
    cholesky.body.statements.push_back(loop(i,b.integer(0),b.read(n),list(std::move(columns))));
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
    solve.body.statements.push_back(b.assign(b.read(intermediate),call(lower_id,types.vector,b.read(factor),b.read(rhs))));
    solve.body.statements.push_back(b.returned(call(upper_id,types.vector,call(types.transpose,types.matrix,b.read(factor)),b.read(intermediate))));
    return {{"solvespd",b.add(std::move(solve))}};
}
}
