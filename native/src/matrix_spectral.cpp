#include "matrix_spectral.hpp"
#include "native_class_builder.hpp"

namespace abc {
void add_matrix_spectral_binding(hir::Module& module,Type owner,MatrixLibraryTypes types,ClassLibraryBinding& result,SourceLocation at){
    NativeClassBuilder b{module,at,owner,types.matrix,Type::invalid,0,0};b.prefix="matrix";
    using Expr=NativeExpr;using Statements=std::vector<hir::Stmt>;
    const auto list=[](auto... items){Statements out;(out.push_back(std::move(items)),...);return out;};
    const auto args=[](auto... items){std::vector<Expr> out;(out.push_back(std::move(items)),...);return out;};
    const auto block=[&](Statements statements){hir::Stmt out;out.location=at;out.statements=std::move(statements);return out;};
    const auto when=[&](Expr condition,Statements yes,Statements no=Statements{}){hir::Stmt out;out.kind=hir::StmtKind::conditional;out.location=at;out.expression=std::move(condition);out.body=std::make_unique<hir::Stmt>(block(std::move(yes)));if(!no.empty())out.alternative=std::make_unique<hir::Stmt>(block(std::move(no)));return out;};
    const auto loop=[&](std::size_t position,Expr first,Expr end,Statements body){body.push_back(b.assign(b.read(position),b.binary("+",b.read(position),b.integer(1),Type::integer)));return block(list(b.assign(b.read(position),std::move(first)),b.loop(position,std::move(end),std::move(body))));};
    const auto number=[&](double value){return b.literal(Type::real,value);};
    const auto add=[&](Expr left,Expr right){return b.binary("+",std::move(left),std::move(right),Type::real);};
    const auto sub=[&](Expr left,Expr right){return b.binary("-",std::move(left),std::move(right),Type::real);};
    const auto mul=[&](Expr left,Expr right){return b.binary("*",std::move(left),std::move(right),Type::real);};
    const auto div=[&](Expr left,Expr right){return b.binary("/",std::move(left),std::move(right),Type::real);};
    const auto neg=[&](Expr value){auto out=b.node(hir::ExprKind::unary,Type::real);out->operation="-";out->left=std::move(value);return out;};
    const auto absolute=[&](Expr value){return b.builtin("abs",args(std::move(value)));};
    const auto root=[&](Expr value){return b.builtin("sqrt",args(std::move(value)));};
    const auto dimension=[&](std::size_t object,unsigned axis){auto out=b.node(hir::ExprKind::array_query,Type::integer);out->left=b.data(object);out->right=b.integer(static_cast<std::int32_t>(axis));out->local=static_cast<unsigned>(ArrayQuery::length);return out;};
    const auto cell=[&](std::size_t object,Expr row,Expr column){auto out=b.index(b.data(object),std::move(row));out->arguments.push_back(std::move(column));return out;};
    const auto vector_cell=[&](std::size_t object,Expr index){auto data=b.node(hir::ExprKind::field,types.reals);data->left=b.read(object);data->local=0;return b.index(std::move(data),std::move(index));};
    const auto call=[&](std::size_t id,Type output,auto... items){auto out=b.node(hir::ExprKind::user_call,output);out->local=id;out->arguments=args(std::move(items)...);return out;};

    auto finite=b.routine("checkfinite",Type::unit,{{owner,"A"}},false);
    const auto a=finite.signature.parameters[0].local,fi=b.local(finite,Type::integer),fj=b.local(finite,Type::integer);
    finite.body.statements.push_back(when(b.binary("=",b.read(a),b.node(hir::ExprKind::default_value,owner),Type::boolean),list(b.call(b.builtin("$matrix_argument_nil",args(b.text(u"A")))))));
    finite.body.statements.push_back(loop(fi,b.integer(0),dimension(a,0),list(loop(fj,b.integer(0),dimension(a,1),list(b.call(b.builtin("$matrix_eigen_finite",args(cell(a,b.read(fi),b.read(fj)),b.read(fi),b.read(fj)))))))));
    const auto finite_id=b.add(std::move(finite));

    auto eigen=b.routine("eigensymmetric",types.eigen_result,{{Type::real,"tol"},{Type::integer,"maxIter"}});
    eigen.signature.parameters[1].reflected_default=std::make_shared<const Value>(1e-12);
    eigen.signature.parameters[2].reflected_default=std::make_shared<const Value>(std::int32_t{100});
    const auto self=eigen.signature.parameters[0].local,tol=eigen.signature.parameters[1].local,max_iter=eigen.signature.parameters[2].local;
    const auto local=[&](Type type,const char* name){return b.local(eigen,type,name);};
    const auto n=local(Type::integer,"$n"),m=local(owner,"$M"),v=local(owner,"$V"),off=local(Type::real,"$off"),iter=local(Type::integer,"$iter"),i=local(Type::integer,"$i"),j=local(Type::integer,"$j"),k=local(Type::integer,"$k"),p=local(Type::integer,"$p"),q=local(Type::integer,"$q"),maximum=local(Type::real,"$maxVal"),value=local(Type::real,"$value");
    const auto app=local(Type::real,"$app"),aqq=local(Type::real,"$aqq"),apq=local(Type::real,"$apq"),tau=local(Type::real,"$tau"),t=local(Type::real,"$t"),c=local(Type::real,"$c"),s=local(Type::real,"$s"),mkp=local(Type::real,"$mkp"),mkq=local(Type::real,"$mkq"),newkp=local(Type::real,"$newkp"),newkq=local(Type::real,"$newkq"),vkp=local(Type::real,"$vkp"),vkq=local(Type::real,"$vkq"),off_norm=local(Type::real,"$offNorm"),values=local(types.vector,"$values"),temporary=local(Type::real,"$tmp"),index=local(Type::integer,"$idx");
    eigen.body.statements.push_back(b.call(b.builtin("$matrix_square",args(dimension(self,0),dimension(self,1)))));
    eigen.body.statements.push_back(b.call(call(finite_id,Type::unit,b.read(self))));
    eigen.body.statements.push_back(when(b.binary("<=",b.read(tol),number(0),Type::boolean),list(b.call(b.builtin("$matrix_eigen_tol_error")))));
    eigen.body.statements.push_back(when(b.binary("<=",b.read(max_iter),b.integer(0),Type::boolean),list(b.call(b.builtin("$matrix_eigen_iter_error")))));
    auto symmetric=call(result.methods.at("issymmetric"),Type::boolean,b.read(self),b.read(tol));
    eigen.body.statements.push_back(when(b.binary("=",std::move(symmetric),b.literal(Type::boolean,false),Type::boolean),list(b.call(b.builtin("$matrix_eigen_symmetric_error")))));
    eigen.body.statements.push_back(b.assign(b.read(n),dimension(self,0)));
    eigen.body.statements.push_back(b.assign(b.read(m),call(result.methods.at("clone"),owner,b.read(self))));
    eigen.body.statements.push_back(b.assign(b.read(v),call(result.static_methods.at("identity"),owner,b.read(n))));
    eigen.body.statements.push_back(b.assign(b.read(off),number(0)));eigen.body.statements.push_back(b.assign(b.read(iter),b.integer(0)));
    Statements iterations;
    // Increment before possible continue, preserving the source number of rotations.
    iterations.push_back(b.assign(b.read(iter),b.binary("+",b.read(iter),b.integer(1),Type::integer)));
    iterations.push_back(b.assign(b.read(off),number(0)));
    auto off_terms=list(b.assign(b.read(off),add(b.read(off),mul(cell(m,b.read(i),b.read(j)),cell(m,b.read(i),b.read(j))))));
    auto off_columns=loop(j,b.binary("+",b.read(i),b.integer(1),Type::integer),b.read(n),std::move(off_terms));
    iterations.push_back(loop(i,b.integer(0),b.read(n),list(std::move(off_columns))));
    hir::Stmt stop;stop.kind=hir::StmtKind::break_stmt;stop.location=at;
    iterations.push_back(when(b.binary("<",root(b.read(off)),b.read(tol),Type::boolean),list(std::move(stop))));
    iterations.push_back(b.assign(b.read(p),b.integer(0)));iterations.push_back(b.assign(b.read(q),b.integer(1)));iterations.push_back(b.assign(b.read(maximum),number(0)));
    iterations.push_back(loop(i,b.integer(0),b.read(n),list(loop(j,b.binary("+",b.read(i),b.integer(1),Type::integer),b.read(n),list(b.assign(b.read(value),absolute(cell(m,b.read(i),b.read(j)))),when(b.binary(">",b.read(value),b.read(maximum),Type::boolean),list(b.assign(b.read(maximum),b.read(value)),b.assign(b.read(p),b.read(i)),b.assign(b.read(q),b.read(j)))))))));
    iterations.push_back(b.assign(b.read(app),cell(m,b.read(p),b.read(p))));iterations.push_back(b.assign(b.read(aqq),cell(m,b.read(q),b.read(q))));iterations.push_back(b.assign(b.read(apq),cell(m,b.read(p),b.read(q))));
    hir::Stmt skip;skip.kind=hir::StmtKind::continue_stmt;skip.location=at;
    iterations.push_back(when(b.binary("<",absolute(b.read(apq)),b.read(tol),Type::boolean),list(std::move(skip))));
    iterations.push_back(b.assign(b.read(tau),div(sub(b.read(aqq),b.read(app)),mul(number(2),b.read(apq)))));
    iterations.push_back(when(b.binary(">=",b.read(tau),number(0),Type::boolean),list(b.assign(b.read(t),div(number(1),add(b.read(tau),root(add(number(1),mul(b.read(tau),b.read(tau)))))))),list(b.assign(b.read(t),div(number(-1),add(neg(b.read(tau)),root(add(number(1),mul(b.read(tau),b.read(tau))))))))));
    iterations.push_back(b.assign(b.read(c),div(number(1),root(add(number(1),mul(b.read(t),b.read(t)))))));iterations.push_back(b.assign(b.read(s),mul(b.read(t),b.read(c))));
    auto matrix_updates=list(
        b.assign(b.read(mkp),cell(m,b.read(k),b.read(p))),b.assign(b.read(mkq),cell(m,b.read(k),b.read(q))),
        b.assign(b.read(newkp),sub(mul(b.read(c),b.read(mkp)),mul(b.read(s),b.read(mkq)))),b.assign(b.read(newkq),add(mul(b.read(s),b.read(mkp)),mul(b.read(c),b.read(mkq)))),
        b.assign(cell(m,b.read(k),b.read(p)),b.read(newkp)),b.assign(cell(m,b.read(p),b.read(k)),b.read(newkp)),b.assign(cell(m,b.read(k),b.read(q)),b.read(newkq)),b.assign(cell(m,b.read(q),b.read(k)),b.read(newkq)));
    auto update_other=when(b.binary("and",b.binary("<>",b.read(k),b.read(p),Type::boolean),b.binary("<>",b.read(k),b.read(q),Type::boolean),Type::boolean),std::move(matrix_updates));
    iterations.push_back(loop(k,b.integer(0),b.read(n),list(std::move(update_other))));
    iterations.push_back(b.assign(cell(m,b.read(p),b.read(p)),sub(b.read(app),mul(b.read(t),b.read(apq)))));iterations.push_back(b.assign(cell(m,b.read(q),b.read(q)),add(b.read(aqq),mul(b.read(t),b.read(apq)))));iterations.push_back(b.assign(cell(m,b.read(p),b.read(q)),number(0)));iterations.push_back(b.assign(cell(m,b.read(q),b.read(p)),number(0)));
    iterations.push_back(loop(k,b.integer(0),b.read(n),list(b.assign(b.read(vkp),cell(v,b.read(k),b.read(p))),b.assign(b.read(vkq),cell(v,b.read(k),b.read(q))),b.assign(cell(v,b.read(k),b.read(p)),sub(mul(b.read(c),b.read(vkp)),mul(b.read(s),b.read(vkq)))),b.assign(cell(v,b.read(k),b.read(q)),add(mul(b.read(s),b.read(vkp)),mul(b.read(c),b.read(vkq)))))));
    eigen.body.statements.push_back(b.loop(iter,b.read(max_iter),std::move(iterations)));
    // The original checks the off-diagonal norm from the last iteration's start.
    eigen.body.statements.push_back(b.assign(b.read(off_norm),root(b.read(off))));
    eigen.body.statements.push_back(when(b.binary(">=",b.read(off_norm),b.read(tol),Type::boolean),list(b.call(b.builtin("$matrix_eigen_convergence_error",args(b.read(max_iter),b.read(off_norm),b.read(tol)))))));
    auto allocated=b.node(hir::ExprKind::class_construct,types.vector);allocated->local=types.vector_length_constructor;allocated->arguments.push_back(b.read(n));eigen.body.statements.push_back(b.assign(b.read(values),std::move(allocated)));
    eigen.body.statements.push_back(loop(i,b.integer(0),b.read(n),list(b.assign(vector_cell(values,b.read(i)),cell(m,b.read(i),b.read(i))))));
    auto swap_columns=loop(k,b.integer(0),b.read(n),list(b.assign(b.read(temporary),cell(v,b.read(k),b.read(i))),b.assign(cell(v,b.read(k),b.read(i)),cell(v,b.read(k),b.read(j))),b.assign(cell(v,b.read(k),b.read(j)),b.read(temporary))));
    auto swaps=list(b.assign(b.read(temporary),vector_cell(values,b.read(i))),b.assign(vector_cell(values,b.read(i)),vector_cell(values,b.read(j))),b.assign(vector_cell(values,b.read(j)),b.read(temporary)),std::move(swap_columns));
    auto ordered=when(b.binary(">",vector_cell(values,b.read(j)),vector_cell(values,b.read(i)),Type::boolean),std::move(swaps));
    auto sort_columns=loop(j,b.binary("+",b.read(i),b.integer(1),Type::integer),b.read(n),list(std::move(ordered)));
    eigen.body.statements.push_back(loop(i,b.integer(0),b.binary("-",b.read(n),b.integer(1),Type::integer),list(std::move(sort_columns))));
    auto pivot=when(b.binary(">",b.read(value),b.read(maximum),Type::boolean),list(b.assign(b.read(maximum),b.read(value)),b.assign(b.read(index),b.read(k))));
    auto find_pivot=loop(k,b.integer(0),b.read(n),list(b.assign(b.read(value),absolute(cell(v,b.read(k),b.read(i)))),std::move(pivot)));
    auto flip=loop(k,b.integer(0),b.read(n),list(b.assign(cell(v,b.read(k),b.read(i)),neg(cell(v,b.read(k),b.read(i))))));
    auto negative=when(b.binary("<",cell(v,b.read(index),b.read(i)),number(0),Type::boolean),list(std::move(flip)));
    eigen.body.statements.push_back(loop(i,b.integer(0),b.read(n),list(b.assign(b.read(maximum),number(0)),b.assign(b.read(index),b.integer(0)),std::move(find_pivot),std::move(negative))));
    auto pair=b.node(hir::ExprKind::tuple_literal,types.eigen_result);pair->arguments=args(b.read(values),b.read(v));eigen.body.statements.push_back(b.returned(std::move(pair)));result.methods["eigensymmetric"]=b.add(std::move(eigen));
}
}
