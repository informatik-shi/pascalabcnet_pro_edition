#include "metrics_binding.hpp"
#include "native_class_builder.hpp"
#include "sorting.hpp"

namespace abc {
bool is_metrics_regression_name(std::string_view name){return name=="mse" || name=="rmse" || name=="mae" || name=="mape" || name=="r2" || name=="medianae" || name=="logloss";}
std::map<std::string,std::size_t> make_metrics_regression_binding(hir::Module& module,Type vector,Type reals,SourceLocation at){
    if(module.routines.size()+7>256 || module.locals.size()+125>4096)
        throw Error("E_LIMIT",at,"Metrics helper limit exceeded","Превышен лимит помощников Metrics");
    NativeClassBuilder b{module,at,vector,reals,Type::invalid,0,0};b.prefix="metrics";
    using Expr=NativeExpr;using Statements=std::vector<hir::Stmt>;
    const auto args=[](auto... items){std::vector<Expr> out;(out.push_back(std::move(items)),...);return out;};
    const auto guard=[&](Expr condition,Expr failure){hir::Stmt out;out.kind=hir::StmtKind::conditional;out.location=at;out.expression=std::move(condition);out.body=std::make_unique<hir::Stmt>(b.call(std::move(failure)));return out;};
    const auto list=[](auto... items){Statements out;(out.push_back(std::move(items)),...);return out;};
    const auto block=[&](Statements statements){hir::Stmt out;out.location=at;out.statements=std::move(statements);return out;};
    const auto when=[&](Expr condition,Statements body){hir::Stmt out;out.kind=hir::StmtKind::conditional;out.location=at;out.expression=std::move(condition);out.body=std::make_unique<hir::Stmt>(block(std::move(body)));return out;};
    const auto loop=[&](std::size_t index,Expr end,Statements body){body.push_back(b.assign(b.read(index),b.binary("+",b.read(index),b.integer(1),Type::integer)));return block(list(b.assign(b.read(index),b.integer(0)),b.loop(index,std::move(end),std::move(body))));};
    const auto real=[&](Expr value){auto out=b.node(hir::ExprKind::convert,Type::real);out->left=std::move(value);return out;};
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
    {
        auto routine=b.routine("mape",Type::real,{{vector,"yTrue"},{vector,"yPred"}},false);
        const auto truth=routine.signature.parameters[0].local,prediction=routine.signature.parameters[1].local;
        const auto count=b.local(routine,Type::integer),used=b.local(routine,Type::integer),index=b.local(routine,Type::integer);
        const auto sum=b.local(routine,Type::real),yt=b.local(routine,Type::real),yp=b.local(routine,Type::real);
        routine.body.statements.push_back(guard(b.binary("=",b.read(truth),b.node(hir::ExprKind::default_value,vector),Type::boolean),b.builtin("$metrics_nil",args(b.integer(0)))));
        routine.body.statements.push_back(guard(b.binary("=",b.read(prediction),b.node(hir::ExprKind::default_value,vector),Type::boolean),b.builtin("$metrics_nil",args(b.integer(1)))));
        routine.body.statements.push_back(b.assign(b.read(count),b.length(b.data(truth))));
        routine.body.statements.push_back(b.call(b.builtin("$ml_vector_lengths",args(b.read(count),b.length(b.data(prediction))))));
        routine.body.statements.push_back(b.assign(b.read(sum),b.literal(Type::real,0.0)));routine.body.statements.push_back(b.assign(b.read(used),b.integer(0)));
        auto difference=b.binary("-",b.read(yt),b.read(yp),Type::real);auto relative=b.binary("/",std::move(difference),b.read(yt),Type::real);
        auto accumulate=when(b.binary("<>",b.read(yt),b.literal(Type::real,0.0),Type::boolean),list(
            b.assign(b.read(sum),b.binary("+",b.read(sum),b.builtin("abs",args(std::move(relative))),Type::real)),
            b.assign(b.read(used),b.binary("+",b.read(used),b.integer(1),Type::integer))));
        routine.body.statements.push_back(loop(index,b.read(count),list(
            b.assign(b.read(yt),b.index(b.data(truth),b.read(index))),b.assign(b.read(yp),b.index(b.data(prediction),b.read(index))),
            b.call(b.builtin("$metrics_mape_finite",args(b.read(yt),b.integer(0)))),b.call(b.builtin("$metrics_mape_finite",args(b.read(yp),b.integer(1)))),std::move(accumulate))));
        routine.body.statements.push_back(guard(b.binary("=",b.read(used),b.integer(0),Type::boolean),b.builtin("$metrics_mape_zero")));
        routine.body.statements.push_back(b.returned(b.binary("/",b.read(sum),real(b.read(used)),Type::real)));result["mape"]=b.add(std::move(routine));
    }
    {
        auto routine=b.routine("r2",Type::real,{{vector,"yTrue"},{vector,"yPred"}},false);
        const auto truth=routine.signature.parameters[0].local,prediction=routine.signature.parameters[1].local;
        const auto count=b.local(routine,Type::integer),index=b.local(routine,Type::integer),sum=b.local(routine,Type::real),mean=b.local(routine,Type::real);
        const auto yt=b.local(routine,Type::real),yp=b.local(routine,Type::real),residual=b.local(routine,Type::real),total=b.local(routine,Type::real),difference=b.local(routine,Type::real);
        routine.body.statements.push_back(guard(b.binary("=",b.read(truth),b.node(hir::ExprKind::default_value,vector),Type::boolean),b.builtin("$metrics_nil",args(b.integer(0)))));
        routine.body.statements.push_back(guard(b.binary("=",b.read(prediction),b.node(hir::ExprKind::default_value,vector),Type::boolean),b.builtin("$metrics_nil",args(b.integer(1)))));
        routine.body.statements.push_back(b.assign(b.read(count),b.length(b.data(truth))));
        routine.body.statements.push_back(b.call(b.builtin("$ml_vector_lengths",args(b.read(count),b.length(b.data(prediction))))));
        routine.body.statements.push_back(guard(b.binary("=",b.read(count),b.integer(0),Type::boolean),b.builtin("$metrics_empty",args(b.text(u"R2")))));
        routine.body.statements.push_back(b.assign(b.read(sum),b.literal(Type::real,0.0)));
        routine.body.statements.push_back(loop(index,b.read(count),list(b.assign(b.read(yt),b.index(b.data(truth),b.read(index))),
            b.call(b.builtin("$metrics_finite",args(b.read(yt),b.integer(0),b.read(index)))),b.assign(b.read(sum),b.binary("+",b.read(sum),b.read(yt),Type::real)))));
        routine.body.statements.push_back(b.assign(b.read(mean),b.binary("/",b.read(sum),real(b.read(count)),Type::real)));
        routine.body.statements.push_back(b.assign(b.read(residual),b.literal(Type::real,0.0)));routine.body.statements.push_back(b.assign(b.read(total),b.literal(Type::real,0.0)));
        routine.body.statements.push_back(loop(index,b.read(count),list(
            b.assign(b.read(yt),b.index(b.data(truth),b.read(index))),b.assign(b.read(yp),b.index(b.data(prediction),b.read(index))),
            b.call(b.builtin("$metrics_finite",args(b.read(yp),b.integer(1),b.read(index)))),
            b.assign(b.read(difference),b.binary("-",b.read(yt),b.read(yp),Type::real)),b.assign(b.read(residual),b.binary("+",b.read(residual),b.binary("*",b.read(difference),b.read(difference),Type::real),Type::real)),
            b.assign(b.read(difference),b.binary("-",b.read(yt),b.read(mean),Type::real)),b.assign(b.read(total),b.binary("+",b.read(total),b.binary("*",b.read(difference),b.read(difference),Type::real),Type::real)))));
        routine.body.statements.push_back(when(b.binary("=",b.read(total),b.literal(Type::real,0.0),Type::boolean),list(
            when(b.binary("=",b.read(residual),b.literal(Type::real,0.0),Type::boolean),list(b.returned(b.literal(Type::real,1.0)))),b.returned(b.literal(Type::real,0.0)))));
        routine.body.statements.push_back(b.returned(b.binary("-",b.literal(Type::real,1.0),b.binary("/",b.read(residual),b.read(total),Type::real),Type::real)));result["r2"]=b.add(std::move(routine));
    }
    {
        auto routine=b.routine("medianae",Type::real,{{vector,"yTrue"},{vector,"yPred"}},false);
        const auto truth=routine.signature.parameters[0].local,prediction=routine.signature.parameters[1].local;
        const auto count=b.local(routine,Type::integer),index=b.local(routine,Type::integer),middle=b.local(routine,Type::integer),errors=b.local(routine,reals);
        const auto yt=b.local(routine,Type::real),yp=b.local(routine,Type::real);
        routine.body.statements.push_back(guard(b.binary("=",b.read(truth),b.node(hir::ExprKind::default_value,vector),Type::boolean),b.builtin("$metrics_nil",args(b.integer(0)))));
        routine.body.statements.push_back(guard(b.binary("=",b.read(prediction),b.node(hir::ExprKind::default_value,vector),Type::boolean),b.builtin("$metrics_nil",args(b.integer(1)))));
        routine.body.statements.push_back(b.assign(b.read(count),b.length(b.data(truth))));
        routine.body.statements.push_back(b.call(b.builtin("$ml_vector_lengths",args(b.read(count),b.length(b.data(prediction))))));
        routine.body.statements.push_back(guard(b.binary("=",b.read(count),b.integer(0),Type::boolean),b.builtin("$metrics_empty",args(b.text(u"MedianAbsoluteError")))));
        auto allocated=b.node(hir::ExprKind::array_new,reals);allocated->arguments=args(b.read(count));routine.body.statements.push_back(b.assign(b.read(errors),std::move(allocated)));
        routine.body.statements.push_back(loop(index,b.read(count),list(
            b.assign(b.read(yt),b.index(b.data(truth),b.read(index))),b.assign(b.read(yp),b.index(b.data(prediction),b.read(index))),
            b.call(b.builtin("$metrics_finite",args(b.read(yt),b.integer(0),b.read(index)))),b.call(b.builtin("$metrics_finite",args(b.read(yp),b.integer(1),b.read(index)))),
            b.assign(b.index(b.read(errors),b.read(index)),b.builtin("abs",args(b.binary("-",b.read(yt),b.read(yp),Type::real)))))));
        auto sorted=b.node(hir::ExprKind::sort_call,Type::unit);sorted->left=b.read(errors);sorted->operation_type=reals;sorted->local=static_cast<unsigned>(SortMethod::system_default);routine.body.statements.push_back(b.call(std::move(sorted)));
        routine.body.statements.push_back(b.assign(b.read(middle),b.binary("div",b.read(count),b.integer(2),Type::integer)));
        routine.body.statements.push_back(when(b.binary("=",b.binary("mod",b.read(count),b.integer(2),Type::integer),b.integer(1),Type::boolean),list(b.returned(b.index(b.read(errors),b.read(middle))))));
        auto lower=b.index(b.read(errors),b.binary("-",b.read(middle),b.integer(1),Type::integer));auto upper=b.index(b.read(errors),b.read(middle));
        routine.body.statements.push_back(b.returned(b.binary("/",b.binary("+",std::move(lower),std::move(upper),Type::real),b.literal(Type::real,2.0),Type::real)));result["medianae"]=b.add(std::move(routine));
    }
    {
        auto routine=b.routine("logloss",Type::real,{{vector,"yTrue"},{vector,"yPred"}},false);
        const auto truth=routine.signature.parameters[0].local,prediction=routine.signature.parameters[1].local;
        const auto count=b.local(routine,Type::integer),index=b.local(routine,Type::integer),sum=b.local(routine,Type::real),yt=b.local(routine,Type::real),probability=b.local(routine,Type::real);
        const auto number=[&](double value){return b.literal(Type::real,value);};
        routine.body.statements.push_back(guard(b.binary("=",b.read(truth),b.node(hir::ExprKind::default_value,vector),Type::boolean),b.builtin("$metrics_nil",args(b.integer(0)))));
        routine.body.statements.push_back(guard(b.binary("=",b.read(prediction),b.node(hir::ExprKind::default_value,vector),Type::boolean),b.builtin("$metrics_nil",args(b.integer(1)))));
        routine.body.statements.push_back(b.assign(b.read(count),b.length(b.data(truth))));
        routine.body.statements.push_back(b.call(b.builtin("$ml_vector_lengths",args(b.read(count),b.length(b.data(prediction))))));
        routine.body.statements.push_back(guard(b.binary("=",b.read(count),b.integer(0),Type::boolean),b.builtin("$metrics_empty",args(b.text(u"LogLoss")))));
        routine.body.statements.push_back(b.assign(b.read(sum),number(0)));
        auto invalid_label=b.binary("and",b.binary("<>",b.read(yt),number(0),Type::boolean),b.binary("<>",b.read(yt),number(1),Type::boolean),Type::boolean);
        auto invalid_probability=b.binary("or",b.binary("<",b.read(probability),number(0),Type::boolean),b.binary(">",b.read(probability),number(1),Type::boolean),Type::boolean);
        auto positive_term=b.binary("*",b.read(yt),b.builtin("ln",args(b.read(probability))),Type::real);
        auto negative_term=b.binary("*",b.binary("-",number(1),b.read(yt),Type::real),b.builtin("ln",args(b.binary("-",number(1),b.read(probability),Type::real))),Type::real);
        routine.body.statements.push_back(loop(index,b.read(count),list(
            b.assign(b.read(yt),b.index(b.data(truth),b.read(index))),b.assign(b.read(probability),b.index(b.data(prediction),b.read(index))),
            b.call(b.builtin("$metrics_finite",args(b.read(yt),b.integer(0),b.read(index)))),b.call(b.builtin("$metrics_finite",args(b.read(probability),b.integer(1),b.read(index)))),
            guard(std::move(invalid_label),b.builtin("$metrics_label",args(b.read(yt)))),guard(std::move(invalid_probability),b.builtin("$metrics_probability",args(b.read(probability)))),
            when(b.binary("<",b.read(probability),number(1e-15),Type::boolean),list(b.assign(b.read(probability),number(1e-15)))),
            when(b.binary(">",b.read(probability),b.binary("-",number(1),number(1e-15),Type::real),Type::boolean),list(b.assign(b.read(probability),b.binary("-",number(1),number(1e-15),Type::real)))),
            b.assign(b.read(sum),b.binary("+",b.read(sum),b.binary("+",std::move(positive_term),std::move(negative_term),Type::real),Type::real)))));
        auto negative=b.node(hir::ExprKind::unary,Type::real);negative->operation="-";negative->left=b.read(sum);
        routine.body.statements.push_back(b.returned(b.binary("/",std::move(negative),real(b.read(count)),Type::real)));result["logloss"]=b.add(std::move(routine));
    }
    return result;
}
}
