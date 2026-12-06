#include "metrics_silhouette_binding.hpp"
#include "native_class_builder.hpp"
#include <limits>

namespace abc {
std::map<std::string,std::size_t> make_metrics_silhouette_binding(hir::Module& module,MetricsSilhouetteTypes types,SourceLocation at){
    if(module.routines.size()+2>256 || module.locals.size()+45>4096)throw Error("E_LIMIT",at,"Silhouette helper limit exceeded","Превышен лимит помощников Silhouette");
    NativeClassBuilder b{module,at,types.matrix,types.data,Type::invalid,0,0};b.prefix="metrics.silhouette";
    using Expr=NativeExpr;using Statements=std::vector<hir::Stmt>;
    const auto args=[](auto... items){std::vector<Expr> out;(out.push_back(std::move(items)),...);return out;};
    const auto list=[](auto... items){Statements out;(out.push_back(std::move(items)),...);return out;};
    const auto block=[&](Statements statements){hir::Stmt out;out.location=at;out.statements=std::move(statements);return out;};
    const auto when=[&](Expr condition,Statements yes,Statements no=Statements{}){hir::Stmt out;out.kind=hir::StmtKind::conditional;out.location=at;out.expression=std::move(condition);out.body=std::make_unique<hir::Stmt>(block(std::move(yes)));if(!no.empty())out.alternative=std::make_unique<hir::Stmt>(block(std::move(no)));return out;};
    const auto loop=[&](std::size_t index,Expr end,Statements body){body.push_back(b.assign(b.read(index),b.binary("+",b.read(index),b.integer(1),Type::integer)));return block(list(b.assign(b.read(index),b.integer(0)),b.loop(index,std::move(end),std::move(body))));};
    const auto number=[&](double value){return b.literal(Type::real,value);};
    const auto real=[&](Expr value){auto out=b.node(hir::ExprKind::convert,Type::real);out->left=std::move(value);return out;};
    const auto item=[&](std::size_t array,Expr index,Type type){auto out=b.index(b.read(array),std::move(index));out->type=type;return out;};
    const auto vector_data=[&](std::size_t value){auto out=b.node(hir::ExprKind::field,types.reals);out->left=b.read(value);out->local=0;return out;};
    auto samples=b.routine("samples",types.vector,{{types.matrix,"X"},{types.indices,"labels"}},false);
    const auto x=samples.signature.parameters[0].local,labels=samples.signature.parameters[1].local;
    const auto n=b.local(samples,Type::integer),p=b.local(samples,Type::integer),classes=b.local(samples,types.indices),ids=b.local(samples,types.indices),sizes=b.local(samples,types.indices),count=b.local(samples,Type::integer),sums=b.local(samples,types.reals),result=b.local(samples,types.vector),i=b.local(samples,Type::integer),t=b.local(samples,Type::integer),j=b.local(samples,Type::integer),c=b.local(samples,Type::integer),own=b.local(samples,Type::integer);
    const auto a=b.local(samples,Type::real),other=b.local(samples,Type::real),difference=b.local(samples,Type::real),distance=b.local(samples,Type::real),a_mean=b.local(samples,Type::real),b_mean=b.local(samples,Type::real),mean=b.local(samples,Type::real),denominator=b.local(samples,Type::real);
    const auto id=[&](Expr index){return item(ids,std::move(index),Type::integer);};
    const auto size=[&](Expr index){return item(sizes,std::move(index),Type::integer);};
    const auto sum=[&](Expr index){return item(sums,std::move(index),Type::real);};
    const auto value=[&](Expr row,Expr column){auto out=b.index(b.data(x),std::move(row));out->arguments=args(std::move(column));return out;};
    const auto output=[&]{return b.index(vector_data(result),b.read(i));};
    samples.body.statements.push_back(when(b.binary("=",b.read(x),b.node(hir::ExprKind::default_value,types.matrix),Type::boolean),list(b.call(b.builtin("$metrics_nil",args(b.integer(4)))))));
    samples.body.statements.push_back(when(b.binary("=",b.read(labels),b.node(hir::ExprKind::default_value,types.indices),Type::boolean),list(b.call(b.builtin("$metrics_nil",args(b.integer(5)))))));
    for(int axis=0;axis<2;++axis){auto length=b.node(hir::ExprKind::array_query,Type::integer);length->left=b.data(x);length->right=b.integer(axis);length->local=static_cast<unsigned>(ArrayQuery::length);samples.body.statements.push_back(b.assign(b.read(axis ? p : n),std::move(length)));}
    samples.body.statements.push_back(when(b.binary("=",b.read(n),b.integer(0),Type::boolean),list(b.call(b.builtin("$metrics_empty",args(b.text(u"SilhouetteSamples")))))));
    samples.body.statements.push_back(b.call(b.builtin("$ml_vector_lengths",args(b.length(b.read(labels)),b.read(n)))));
    auto encoded=b.node(hir::ExprKind::array_operation,types.indices);encoded->operation_type=types.indices;encoded->local=static_cast<unsigned>(ArrayOperation::ml_encode_labels_int);encoded->arguments=args(b.read(labels),b.read(classes));samples.body.statements.push_back(b.assign(b.read(ids),std::move(encoded)));
    samples.body.statements.push_back(b.assign(b.read(count),b.length(b.read(classes))));auto allocated_sizes=b.node(hir::ExprKind::array_new,types.indices);allocated_sizes->arguments=args(b.read(count));samples.body.statements.push_back(b.assign(b.read(sizes),std::move(allocated_sizes)));
    samples.body.statements.push_back(loop(i,b.read(n),list(b.assign(size(id(b.read(i))),b.binary("+",size(id(b.read(i))),b.integer(1),Type::integer)))));
    samples.body.statements.push_back(when(b.binary("<",b.read(count),b.integer(2),Type::boolean),list(b.call(b.builtin("$metrics_silhouette_clusters")))));
    auto created=b.node(hir::ExprKind::class_construct,types.vector);created->local=types.vector_constructor;created->arguments=args(b.read(n));samples.body.statements.push_back(b.assign(b.read(result),std::move(created)));
    auto allocated_sums=b.node(hir::ExprKind::array_new,types.reals);allocated_sums->arguments=args(b.read(count));samples.body.statements.push_back(b.assign(b.read(sums),std::move(allocated_sums)));
    Statements point;point.push_back(loop(c,b.read(count),list(b.assign(sum(b.read(c)),number(0)))));
    Statements pair;pair.push_back(b.assign(b.read(distance),number(0)));
    pair.push_back(loop(j,b.read(p),list(b.assign(b.read(a),value(b.read(i),b.read(j))),b.call(b.builtin("$metrics_finite",args(b.read(a),b.integer(4),b.read(i)))),b.assign(b.read(other),value(b.read(t),b.read(j))),b.call(b.builtin("$metrics_finite",args(b.read(other),b.integer(4),b.read(t)))),b.assign(b.read(difference),b.binary("-",b.read(a),b.read(other),Type::real)),b.assign(b.read(distance),b.binary("+",b.read(distance),b.binary("*",b.read(difference),b.read(difference),Type::real),Type::real)))));
    pair.push_back(b.assign(sum(id(b.read(t))),b.binary("+",sum(id(b.read(t))),b.builtin("sqrt",args(b.read(distance))),Type::real)));
    point.push_back(loop(t,b.read(n),list(when(b.binary("<>",b.read(t),b.read(i),Type::boolean),std::move(pair)))));point.push_back(b.assign(b.read(own),id(b.read(i))));
    Statements averaged;averaged.push_back(b.assign(b.read(a_mean),b.binary("/",sum(b.read(own)),real(b.binary("-",size(b.read(own)),b.integer(1),Type::integer)),Type::real)));averaged.push_back(b.assign(b.read(b_mean),number(std::numeric_limits<double>::max())));
    averaged.push_back(loop(c,b.read(count),list(when(b.binary("and",b.binary("<>",b.read(c),b.read(own),Type::boolean),b.binary("<>",size(b.read(c)),b.integer(0),Type::boolean),Type::boolean),list(b.assign(b.read(mean),b.binary("/",sum(b.read(c)),real(size(b.read(c))),Type::real)),when(b.binary("<",b.read(mean),b.read(b_mean),Type::boolean),list(b.assign(b.read(b_mean),b.read(mean)))))))));
    averaged.push_back(when(b.binary("or",b.binary("=",b.read(b_mean),number(std::numeric_limits<double>::infinity()),Type::boolean),b.binary("=",b.read(b_mean),number(-std::numeric_limits<double>::infinity()),Type::boolean),Type::boolean),list(b.assign(b.read(b_mean),number(0)))));
    averaged.push_back(b.assign(b.read(denominator),b.builtin("max",args(b.read(a_mean),b.read(b_mean)))));
    averaged.push_back(when(b.binary("=",b.read(denominator),number(0),Type::boolean),list(b.assign(output(),number(0))),list(b.assign(output(),b.binary("/",b.binary("-",b.read(b_mean),b.read(a_mean),Type::real),b.read(denominator),Type::real)))));
    point.push_back(when(b.binary("<=",size(b.read(own)),b.integer(1),Type::boolean),list(b.assign(output(),number(0))),std::move(averaged)));samples.body.statements.push_back(loop(i,b.read(n),std::move(point)));samples.body.statements.push_back(b.returned(b.read(result)));const auto samples_id=b.add(std::move(samples));
    auto score=b.routine("score",Type::real,{{types.matrix,"X"},{types.indices,"labels"}},false);const auto values=b.local(score,types.vector),length=b.local(score,Type::integer),index=b.local(score,Type::integer),total=b.local(score,Type::real);
    auto call=b.node(hir::ExprKind::user_call,types.vector);call->local=samples_id;call->arguments=args(b.read(score.signature.parameters[0].local),b.read(score.signature.parameters[1].local));score.body.statements.push_back(b.assign(b.read(values),std::move(call)));score.body.statements.push_back(b.assign(b.read(length),b.length(vector_data(values))));score.body.statements.push_back(b.assign(b.read(total),number(0)));
    score.body.statements.push_back(loop(index,b.read(length),list(b.assign(b.read(total),b.binary("+",b.read(total),b.index(vector_data(values),b.read(index)),Type::real)))));score.body.statements.push_back(when(b.binary("=",b.read(length),b.integer(0),Type::boolean),list(b.returned(number(0)))));score.body.statements.push_back(b.returned(b.binary("/",b.read(total),real(b.read(length)),Type::real)));const auto score_id=b.add(std::move(score));return {{"silhouettesamples",samples_id},{"silhouettescore",score_id}};
}
}
