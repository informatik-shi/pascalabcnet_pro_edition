#include "metrics_binding.hpp"
#include "native_class_builder.hpp"

namespace abc {
bool is_metrics_regression_name(std::string_view name){return name=="mse" || name=="rmse" || name=="mae";}
std::map<std::string,std::size_t> make_metrics_regression_binding(hir::Module& module,Type vector,Type reals,SourceLocation at){
    if(module.routines.size()+3>256 || module.locals.size()+30>4096)
        throw Error("E_LIMIT",at,"Metrics helper limit exceeded","Превышен лимит помощников Metrics");
    NativeClassBuilder b{module,at,vector,reals,Type::invalid,0,0};b.prefix="metrics";
    using Expr=NativeExpr;using Statements=std::vector<hir::Stmt>;
    const auto args=[](auto... items){std::vector<Expr> out;(out.push_back(std::move(items)),...);return out;};
    const auto guard=[&](Expr condition,Expr failure){hir::Stmt out;out.kind=hir::StmtKind::conditional;out.location=at;out.expression=std::move(condition);out.body=std::make_unique<hir::Stmt>(b.call(std::move(failure)));return out;};
    std::map<std::string,std::size_t> result;
    for(bool absolute:{false,true}){
        auto routine=b.routine(absolute ? "mae" : "mse",Type::real,{{vector,"yTrue"},{vector,"yPred"}},false);
        const auto truth=routine.signature.parameters[0].local,prediction=routine.signature.parameters[1].local;
        const auto count=b.local(routine,Type::integer),index=b.local(routine,Type::integer),sum=b.local(routine,Type::real);
        const auto yt=b.local(routine,Type::real),yp=b.local(routine,Type::real),difference=b.local(routine,Type::real);
        routine.body.statements.push_back(guard(b.binary("=",b.read(truth),b.node(hir::ExprKind::default_value,vector),Type::boolean),b.builtin("$metrics_nil",args(b.integer(0)))));
        routine.body.statements.push_back(guard(b.binary("=",b.read(prediction),b.node(hir::ExprKind::default_value,vector),Type::boolean),b.builtin("$metrics_nil",args(b.integer(1)))));
        routine.body.statements.push_back(b.assign(b.read(count),b.length(b.data(truth))));
        routine.body.statements.push_back(b.call(b.builtin("$ml_vector_lengths",args(b.read(count),b.length(b.data(prediction))))));
        routine.body.statements.push_back(guard(b.binary("=",b.read(count),b.integer(0),Type::boolean),b.builtin("$metrics_empty",args(b.text(absolute ? u"MAE" : u"MSE")))));
        routine.body.statements.push_back(b.assign(b.read(sum),b.literal(Type::real,0.0)));
        routine.body.statements.push_back(b.assign(b.read(index),b.integer(0)));
        Statements steps;
        steps.push_back(b.assign(b.read(yt),b.index(b.data(truth),b.read(index))));
        steps.push_back(b.assign(b.read(yp),b.index(b.data(prediction),b.read(index))));
        steps.push_back(b.call(b.builtin("$metrics_finite",args(b.read(yt),b.integer(0),b.read(index)))));
        steps.push_back(b.call(b.builtin("$metrics_finite",args(b.read(yp),b.integer(1),b.read(index)))));
        steps.push_back(b.assign(b.read(difference),b.binary("-",b.read(yt),b.read(yp),Type::real)));
        auto value=absolute ? b.builtin("abs",args(b.read(difference))) : b.binary("*",b.read(difference),b.read(difference),Type::real);
        steps.push_back(b.assign(b.read(sum),b.binary("+",b.read(sum),std::move(value),Type::real)));
        steps.push_back(b.assign(b.read(index),b.binary("+",b.read(index),b.integer(1),Type::integer)));
        routine.body.statements.push_back(b.loop(index,b.read(count),std::move(steps)));
        auto denominator=b.node(hir::ExprKind::convert,Type::real);denominator->left=b.read(count);
        routine.body.statements.push_back(b.returned(b.binary("/",b.read(sum),std::move(denominator),Type::real)));
        result[absolute ? "mae" : "mse"]=b.add(std::move(routine));
    }
    auto rmse=b.routine("rmse",Type::real,{{vector,"yTrue"},{vector,"yPred"}},false);
    auto mse=b.node(hir::ExprKind::user_call,Type::real);mse->local=result.at("mse");mse->arguments=args(b.read(rmse.signature.parameters[0].local),b.read(rmse.signature.parameters[1].local));
    rmse.body.statements.push_back(b.returned(b.builtin("sqrt",args(std::move(mse)))));result["rmse"]=b.add(std::move(rmse));
    return result;
}
}
