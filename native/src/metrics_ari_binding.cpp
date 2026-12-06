#include "metrics_ari_binding.hpp"
#include "native_class_builder.hpp"
#include "array_operations.hpp"

namespace abc {
std::size_t make_adjusted_rand_binding(hir::Module& module,Type indices,Type matrix,SourceLocation at){
    if(module.routines.size()+2>256 || module.locals.size()+40>4096)throw Error("E_LIMIT",at,"AdjustedRandIndex helper limit exceeded","Превышен лимит помощников AdjustedRandIndex");
    NativeClassBuilder b{module,at,Type::invalid,matrix,Type::invalid,0,0};b.prefix="metrics.ari";
    using Expr=NativeExpr;using Statements=std::vector<hir::Stmt>;
    const auto args=[](auto... items){std::vector<Expr> out;(out.push_back(std::move(items)),...);return out;};
    const auto list=[](auto... items){Statements out;(out.push_back(std::move(items)),...);return out;};
    const auto block=[&](Statements statements){hir::Stmt out;out.location=at;out.statements=std::move(statements);return out;};
    const auto when=[&](Expr condition,Statements body){hir::Stmt out;out.kind=hir::StmtKind::conditional;out.location=at;out.expression=std::move(condition);out.body=std::make_unique<hir::Stmt>(block(std::move(body)));return out;};
    const auto loop=[&](std::size_t index,Expr end,Statements body){body.push_back(b.assign(b.read(index),b.binary("+",b.read(index),b.integer(1),Type::integer)));return block(list(b.assign(b.read(index),b.integer(0)),b.loop(index,std::move(end),std::move(body))));};
    const auto converted=[&](Expr value,Type type){auto out=b.node(hir::ExprKind::convert,type);out->left=std::move(value);return out;};
    const auto number=[&](double value){return b.literal(Type::real,value);};
    const auto wide=[&](std::int64_t value){return b.literal(Type::int64,value);};
    const auto call=[&](std::size_t id,Type type,auto... values){auto out=b.node(hir::ExprKind::user_call,type);out->local=id;out->arguments=args(std::move(values)...);return out;};
    // The source multiplies two Int32 values before division by 2.0. Preserve
    // its unchecked signed wrap, including n >= 46342, without changing normal
    // checked Pascal arithmetic elsewhere in the native compiler.
    auto pairs=b.routine("pairs",Type::real,{{Type::integer,"n"}},false);const auto value=pairs.signature.parameters[0].local,product=b.local(pairs,Type::int64);
    pairs.body.statements.push_back(b.assign(b.read(product),b.binary("mod",b.binary("*",converted(b.read(value),Type::int64),converted(b.binary("-",b.read(value),b.integer(1),Type::integer),Type::int64),Type::int64),wide(4294967296LL),Type::int64)));
    pairs.body.statements.push_back(when(b.binary(">",b.read(product),wide(2147483647),Type::boolean),list(b.assign(b.read(product),b.binary("-",b.read(product),wide(4294967296LL),Type::int64)))));
    pairs.body.statements.push_back(b.returned(b.binary("/",converted(b.read(product),Type::real),number(2),Type::real)));const auto pairs_id=b.add(std::move(pairs));
    auto routine=b.routine("adjustedrandindex",Type::real,{{indices,"yTrue"},{indices,"yPred"}},false);
    const auto truth=routine.signature.parameters[0].local,prediction=routine.signature.parameters[1].local;
    const auto n=b.local(routine,Type::integer),classes_true=b.local(routine,indices),classes_pred=b.local(routine,indices),encoded_true=b.local(routine,indices),encoded_pred=b.local(routine,indices),rows=b.local(routine,Type::integer),columns=b.local(routine,Type::integer),table=b.local(routine,matrix),i=b.local(routine,Type::integer),j=b.local(routine,Type::integer),x=b.local(routine,Type::integer),sum=b.local(routine,Type::integer);
    const auto nij=b.local(routine,Type::real),ai=b.local(routine,Type::real),bj=b.local(routine,Type::real),total=b.local(routine,Type::real),expected=b.local(routine,Type::real),maximum=b.local(routine,Type::real),denominator=b.local(routine,Type::real);
    const auto indexed=[&](std::size_t array,Expr index){auto out=b.index(b.read(array),std::move(index));out->type=Type::integer;return out;};
    const auto cell=[&](Expr row,Expr column){auto out=indexed(table,std::move(row));out->arguments=args(std::move(column));return out;};
    for(int parameter=0;parameter<2;++parameter)routine.body.statements.push_back(when(b.binary("=",b.read(parameter ? prediction : truth),b.node(hir::ExprKind::default_value,indices),Type::boolean),list(b.call(b.builtin("$metrics_nil",args(b.integer(parameter)))))));
    routine.body.statements.push_back(b.assign(b.read(n),b.length(b.read(truth))));routine.body.statements.push_back(b.call(b.builtin("$ml_vector_lengths",args(b.read(n),b.length(b.read(prediction))))));
    routine.body.statements.push_back(when(b.binary("<",b.read(n),b.integer(2),Type::boolean),list(b.returned(number(1)))));
    const auto encode=[&](std::size_t labels,std::size_t classes){auto out=b.node(hir::ExprKind::array_operation,indices);out->operation_type=indices;out->local=static_cast<unsigned>(ArrayOperation::ml_encode_labels_int);out->arguments=args(b.read(labels),b.read(classes));return out;};
    routine.body.statements.push_back(b.assign(b.read(encoded_true),encode(truth,classes_true)));routine.body.statements.push_back(b.assign(b.read(encoded_pred),encode(prediction,classes_pred)));
    routine.body.statements.push_back(b.assign(b.read(rows),b.length(b.read(classes_true))));routine.body.statements.push_back(b.assign(b.read(columns),b.length(b.read(classes_pred))));
    auto allocated=b.node(hir::ExprKind::array_new,matrix);allocated->arguments=args(b.read(rows),b.read(columns));routine.body.statements.push_back(b.assign(b.read(table),std::move(allocated)));
    routine.body.statements.push_back(loop(i,b.read(n),list(b.assign(cell(indexed(encoded_true,b.read(i)),indexed(encoded_pred,b.read(i))),b.binary("+",cell(indexed(encoded_true,b.read(i)),indexed(encoded_pred,b.read(i))),b.integer(1),Type::integer)))));
    for(auto slot:{nij,ai,bj})routine.body.statements.push_back(b.assign(b.read(slot),number(0)));
    const auto add_pairs=[&](std::size_t target,std::size_t count){return when(b.binary(">=",b.read(count),b.integer(2),Type::boolean),list(b.assign(b.read(target),b.binary("+",b.read(target),call(pairs_id,Type::real,b.read(count)),Type::real))));};
    routine.body.statements.push_back(loop(i,b.read(rows),list(loop(j,b.read(columns),list(b.assign(b.read(x),cell(b.read(i),b.read(j))),add_pairs(nij,x))))));
    routine.body.statements.push_back(loop(i,b.read(rows),list(b.assign(b.read(sum),b.integer(0)),loop(j,b.read(columns),list(b.assign(b.read(sum),b.binary("+",b.read(sum),cell(b.read(i),b.read(j)),Type::integer)))),add_pairs(ai,sum))));
    routine.body.statements.push_back(loop(j,b.read(columns),list(b.assign(b.read(sum),b.integer(0)),loop(i,b.read(rows),list(b.assign(b.read(sum),b.binary("+",b.read(sum),cell(b.read(i),b.read(j)),Type::integer)))),add_pairs(bj,sum))));
    routine.body.statements.push_back(b.assign(b.read(total),call(pairs_id,Type::real,b.read(n))));routine.body.statements.push_back(b.assign(b.read(expected),b.binary("/",b.binary("*",b.read(ai),b.read(bj),Type::real),b.read(total),Type::real)));
    routine.body.statements.push_back(b.assign(b.read(maximum),b.binary("*",number(0.5),b.binary("+",b.read(ai),b.read(bj),Type::real),Type::real)));routine.body.statements.push_back(b.assign(b.read(denominator),b.binary("-",b.read(maximum),b.read(expected),Type::real)));
    routine.body.statements.push_back(when(b.binary("=",b.read(denominator),number(0),Type::boolean),list(when(b.binary("=",b.read(nij),b.read(maximum),Type::boolean),list(b.returned(number(1)))),b.returned(number(0)))));
    routine.body.statements.push_back(b.returned(b.binary("/",b.binary("-",b.read(nij),b.read(expected),Type::real),b.read(denominator),Type::real)));return b.add(std::move(routine));
}
}
