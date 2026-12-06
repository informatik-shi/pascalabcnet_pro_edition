#include "metrics_binding.hpp"
#include "metrics_multiclass_binding.hpp"
#include "native_class_builder.hpp"
#include "sorting.hpp"

namespace abc {
bool is_metrics_regression_name(std::string_view name){return name=="mse" || name=="rmse" || name=="mae" || name=="mape" || name=="r2" || name=="medianae" || name=="logloss" || name=="roc" || name=="auc" || name=="accuracy" || name=="precision" || name=="recall" || name=="f1" || name=="specificity" || name=="balancedaccuracy" || name=="classificationreport" || name=="adjustedrandindex" || name=="silhouettesamples" || name=="silhouettescore" || name=="calinskiharabaszscore" || name=="daviesbouldinscore";}
std::map<std::string,std::size_t> make_metrics_regression_binding(hir::Module& module,MetricsLibraryTypes types,SourceLocation at){
    const auto vector=types.vector,reals=types.reals,indices=types.indices,roc_result=types.roc_result;const auto vector_constructor=types.vector_constructor;
    if(module.routines.size()+21>256 || module.locals.size()+410>4096)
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
    const auto number=[&](double value){return b.literal(Type::real,value);};
    const auto increment=[&](std::size_t slot){return b.assign(b.read(slot),b.binary("+",b.read(slot),b.integer(1),Type::integer));};
    const auto choose=[&](Expr condition,Statements yes,Statements no){auto out=when(std::move(condition),std::move(yes));out.alternative=std::make_unique<hir::Stmt>(block(std::move(no)));return out;};
    const auto array=[&](Type type,Expr count){auto out=b.node(hir::ExprKind::array_new,type);out->arguments=args(std::move(count));return out;};
    const auto integer_item=[&](std::size_t values,Expr index){auto out=b.index(b.read(values),std::move(index));out->type=Type::integer;return out;};
    const auto allocate_vector=[&](Expr count){auto out=b.node(hir::ExprKind::class_construct,vector);out->local=vector_constructor;out->arguments=args(std::move(count));return out;};
    const auto validate=[&](hir::RoutineBody& routine,std::size_t truth,std::size_t prediction,std::size_t count,std::u16string name){
        routine.body.statements.push_back(guard(b.binary("=",b.read(truth),b.node(hir::ExprKind::default_value,vector),Type::boolean),b.builtin("$metrics_nil",args(b.integer(0)))));
        routine.body.statements.push_back(guard(b.binary("=",b.read(prediction),b.node(hir::ExprKind::default_value,vector),Type::boolean),b.builtin("$metrics_nil",args(b.integer(1)))));
        routine.body.statements.push_back(b.assign(b.read(count),b.length(b.data(truth))));
        routine.body.statements.push_back(b.call(b.builtin("$ml_vector_lengths",args(b.read(count),b.length(b.data(prediction))))));
        routine.body.statements.push_back(guard(b.binary("=",b.read(count),b.integer(0),Type::boolean),b.builtin("$metrics_empty",args(b.text(std::move(name))))));
    };
    {
        auto routine=b.routine("roc",roc_result,{{vector,"yTrue"},{vector,"yPred"}},false);
        const auto truth=routine.signature.parameters[0].local,prediction=routine.signature.parameters[1].local;
        const auto count=b.local(routine,Type::integer),index=b.local(routine,Type::integer),positive=b.local(routine,Type::integer),negative=b.local(routine,Type::integer);
        const auto yt=b.local(routine,Type::real),probability=b.local(routine,Type::real),keys=b.local(routine,reals),order=b.local(routine,indices);
        const auto tp=b.local(routine,Type::integer),fp=b.local(routine,Type::integer),k=b.local(routine,Type::integer),used=b.local(routine,Type::integer);
        const auto score=b.local(routine,Type::real),group_positive=b.local(routine,Type::integer),group_negative=b.local(routine,Type::integer);
        const auto fprs=b.local(routine,reals),tprs=b.local(routine,reals),fpr=b.local(routine,vector),tpr=b.local(routine,vector);
        validate(routine,truth,prediction,count,u"ROC");
        routine.body.statements.push_back(b.assign(b.read(positive),b.integer(0)));routine.body.statements.push_back(b.assign(b.read(negative),b.integer(0)));
        auto invalid_label=b.binary("and",b.binary("<>",b.read(yt),number(0),Type::boolean),b.binary("<>",b.read(yt),number(1),Type::boolean),Type::boolean);
        auto invalid_probability=b.binary("or",b.binary("<",b.read(probability),number(0),Type::boolean),b.binary(">",b.read(probability),number(1),Type::boolean),Type::boolean);
        routine.body.statements.push_back(loop(index,b.read(count),list(
            b.assign(b.read(yt),b.index(b.data(truth),b.read(index))),b.assign(b.read(probability),b.index(b.data(prediction),b.read(index))),
            b.call(b.builtin("$metrics_finite",args(b.read(yt),b.integer(0),b.read(index)))),b.call(b.builtin("$metrics_finite",args(b.read(probability),b.integer(1),b.read(index)))),
            guard(std::move(invalid_label),b.builtin("$metrics_label",args(b.read(yt)))),guard(std::move(invalid_probability),b.builtin("$metrics_probability",args(b.read(probability)))),
            choose(b.binary("=",b.read(yt),number(1),Type::boolean),list(increment(positive)),list(increment(negative))))));
        routine.body.statements.push_back(guard(b.binary("or",b.binary("=",b.read(positive),b.integer(0),Type::boolean),b.binary("=",b.read(negative),b.integer(0),Type::boolean),Type::boolean),b.builtin("$metrics_roc_classes")));
        routine.body.statements.push_back(b.assign(b.read(keys),array(reals,b.read(count))));routine.body.statements.push_back(b.assign(b.read(order),array(indices,b.read(count))));
        auto negated=b.node(hir::ExprKind::unary,Type::real);negated->operation="-";negated->left=b.index(b.data(prediction),b.read(index));
        routine.body.statements.push_back(loop(index,b.read(count),list(b.assign(b.index(b.read(keys),b.read(index)),std::move(negated)),b.assign(integer_item(order,b.read(index)),b.read(index)))));
        // Sorting negative scores ascending gives descending probabilities. Tie
        // order is immaterial: each equal-score group is consumed as a whole.
        auto sorted=b.node(hir::ExprKind::sort_call,Type::unit);sorted->left=b.read(keys);sorted->arguments=args(b.read(order));sorted->operation_type=reals;
        sorted->local=static_cast<unsigned>(SortMethod::system_pair_default)|(static_cast<std::size_t>(indices)<<20U);routine.body.statements.push_back(b.call(std::move(sorted)));
        routine.body.statements.push_back(b.assign(b.read(fprs),array(reals,b.binary("+",b.read(count),b.integer(1),Type::integer))));
        routine.body.statements.push_back(b.assign(b.read(tprs),array(reals,b.binary("+",b.read(count),b.integer(1),Type::integer))));
        routine.body.statements.push_back(b.assign(b.index(b.read(fprs),b.integer(0)),number(0)));routine.body.statements.push_back(b.assign(b.index(b.read(tprs),b.integer(0)),number(0)));
        routine.body.statements.push_back(b.assign(b.read(tp),b.integer(0)));routine.body.statements.push_back(b.assign(b.read(fp),b.integer(0)));
        routine.body.statements.push_back(b.assign(b.read(k),b.integer(0)));routine.body.statements.push_back(b.assign(b.read(used),b.integer(1)));
        hir::Stmt stop;stop.kind=hir::StmtKind::break_stmt;stop.location=at;
        auto group=b.loop(k,b.read(count),list(
            when(b.binary("<>",b.index(b.data(prediction),integer_item(order,b.read(k))),b.read(score),Type::boolean),list(std::move(stop))),
            choose(b.binary("=",b.index(b.data(truth),integer_item(order,b.read(k))),number(1),Type::boolean),list(increment(group_positive)),list(increment(group_negative))),increment(k)));
        routine.body.statements.push_back(b.loop(k,b.read(count),list(
            b.assign(b.read(score),b.index(b.data(prediction),integer_item(order,b.read(k)))),b.assign(b.read(group_positive),b.integer(0)),b.assign(b.read(group_negative),b.integer(0)),std::move(group),
            b.assign(b.read(tp),b.binary("+",b.read(tp),b.read(group_positive),Type::integer)),b.assign(b.read(fp),b.binary("+",b.read(fp),b.read(group_negative),Type::integer)),
            b.assign(b.index(b.read(tprs),b.read(used)),b.binary("/",real(b.read(tp)),real(b.read(positive)),Type::real)),
            b.assign(b.index(b.read(fprs),b.read(used)),b.binary("/",real(b.read(fp)),real(b.read(negative)),Type::real)),increment(used))));
        routine.body.statements.push_back(b.assign(b.read(fpr),allocate_vector(b.read(used))));routine.body.statements.push_back(b.assign(b.read(tpr),allocate_vector(b.read(used))));
        routine.body.statements.push_back(loop(index,b.read(used),list(b.assign(b.index(b.data(fpr),b.read(index)),b.index(b.read(fprs),b.read(index))),b.assign(b.index(b.data(tpr),b.read(index)),b.index(b.read(tprs),b.read(index))))));
        auto returned=b.node(hir::ExprKind::tuple_literal,roc_result);returned->arguments=args(b.read(fpr),b.read(tpr));routine.body.statements.push_back(b.returned(std::move(returned)));result["roc"]=b.add(std::move(routine));
    }
    {
        auto routine=b.routine("auc",Type::real,{{vector,"yTrue"},{vector,"yPred"}},false);
        const auto truth=routine.signature.parameters[0].local,prediction=routine.signature.parameters[1].local;
        const auto count=b.local(routine,Type::integer),curve=b.local(routine,roc_result),fpr=b.local(routine,vector),tpr=b.local(routine,vector),index=b.local(routine,Type::integer);
        const auto area=b.local(routine,Type::real),dx=b.local(routine,Type::real),average=b.local(routine,Type::real);
        validate(routine,truth,prediction,count,u"AUC");
        auto call=b.node(hir::ExprKind::user_call,roc_result);call->local=result.at("roc");call->arguments=args(b.read(truth),b.read(prediction));routine.body.statements.push_back(b.assign(b.read(curve),std::move(call)));
        for(const auto& [slot,field]:{std::pair{fpr,0U},std::pair{tpr,1U}}){auto item=b.node(hir::ExprKind::field,vector);item->left=b.read(curve);item->local=field;routine.body.statements.push_back(b.assign(b.read(slot),std::move(item)));}
        routine.body.statements.push_back(b.assign(b.read(count),b.length(b.data(fpr))));routine.body.statements.push_back(b.call(b.builtin("$ml_vector_lengths",args(b.read(count),b.length(b.data(tpr))))));
        routine.body.statements.push_back(guard(b.binary("<",b.read(count),b.integer(2),Type::boolean),b.builtin("$metrics_empty",args(b.text(u"AUC")))));
        routine.body.statements.push_back(b.assign(b.read(area),number(0)));routine.body.statements.push_back(b.assign(b.read(index),b.integer(1)));
        routine.body.statements.push_back(b.loop(index,b.read(count),list(
            b.assign(b.read(dx),b.binary("-",b.index(b.data(fpr),b.read(index)),b.index(b.data(fpr),b.binary("-",b.read(index),b.integer(1),Type::integer)),Type::real)),
            b.call(b.builtin("$metrics_finite",args(b.read(dx),b.integer(2),b.read(index)))),
            b.assign(b.read(average),b.binary("/",b.binary("+",b.index(b.data(tpr),b.read(index)),b.index(b.data(tpr),b.binary("-",b.read(index),b.integer(1),Type::integer)),Type::real),number(2),Type::real)),
            b.call(b.builtin("$metrics_finite",args(b.read(average),b.integer(3),b.read(index)))),
            b.assign(b.read(area),b.binary("+",b.read(area),b.binary("*",b.read(dx),b.read(average),Type::real),Type::real)),increment(index))));
        routine.body.statements.push_back(b.returned(b.read(area)));result["auc"]=b.add(std::move(routine));
    }
    const auto validate_arrays=[&](hir::RoutineBody& routine,std::size_t truth,std::size_t prediction,std::size_t count,std::u16string name){
        routine.body.statements.push_back(guard(b.binary("=",b.read(truth),b.node(hir::ExprKind::default_value,indices),Type::boolean),b.builtin("$metrics_nil",args(b.integer(0)))));
        routine.body.statements.push_back(guard(b.binary("=",b.read(prediction),b.node(hir::ExprKind::default_value,indices),Type::boolean),b.builtin("$metrics_nil",args(b.integer(1)))));
        routine.body.statements.push_back(b.assign(b.read(count),b.length(b.read(truth))));
        routine.body.statements.push_back(b.call(b.builtin("$ml_vector_lengths",args(b.read(count),b.length(b.read(prediction))))));
        routine.body.statements.push_back(guard(b.binary("=",b.read(count),b.integer(0),Type::boolean),b.builtin("$metrics_empty",args(b.text(std::move(name))))));
    };
    {
        auto routine=b.routine("accuracy",Type::real,{{indices,"yTrue"},{indices,"yPred"}},false);
        const auto truth=routine.signature.parameters[0].local,prediction=routine.signature.parameters[1].local;
        const auto count=b.local(routine,Type::integer),index=b.local(routine,Type::integer),correct=b.local(routine,Type::integer);
        validate_arrays(routine,truth,prediction,count,u"Accuracy");routine.body.statements.push_back(b.assign(b.read(correct),b.integer(0)));
        routine.body.statements.push_back(loop(index,b.read(count),list(when(b.binary("=",integer_item(truth,b.read(index)),integer_item(prediction,b.read(index)),Type::boolean),list(increment(correct))))));
        routine.body.statements.push_back(b.returned(b.binary("/",real(b.read(correct)),real(b.read(count)),Type::real)));result["accuracy"]=b.add(std::move(routine));
    }
    auto counts=b.routine("binary.counts",indices,{{indices,"yTrue"},{indices,"yPred"}},false);
    const auto truth=counts.signature.parameters[0].local,prediction=counts.signature.parameters[1].local;
    const auto count=b.local(counts,Type::integer),index=b.local(counts,Type::integer),labels=b.local(counts,indices),classes=b.local(counts,Type::integer),last=b.local(counts,Type::integer),positive=b.local(counts,Type::integer);
    const auto tp=b.local(counts,Type::integer),fp=b.local(counts,Type::integer),fn=b.local(counts,Type::integer),tn=b.local(counts,Type::integer),output=b.local(counts,indices);
    validate_arrays(counts,truth,prediction,count,u"ConfusionMatrix");
    counts.body.statements.push_back(b.assign(b.read(labels),array(indices,b.binary("*",b.read(count),b.integer(2),Type::integer))));
    counts.body.statements.push_back(loop(index,b.read(count),list(b.assign(integer_item(labels,b.read(index)),integer_item(truth,b.read(index))),b.assign(integer_item(labels,b.binary("+",b.read(index),b.read(count),Type::integer)),integer_item(prediction,b.read(index))))));
    auto sorted=b.node(hir::ExprKind::sort_call,Type::unit);sorted->left=b.read(labels);sorted->operation_type=indices;sorted->local=static_cast<unsigned>(SortMethod::system_default);counts.body.statements.push_back(b.call(std::move(sorted)));
    counts.body.statements.push_back(b.assign(b.read(classes),b.integer(1)));counts.body.statements.push_back(b.assign(b.read(last),integer_item(labels,b.integer(0))));
    counts.body.statements.push_back(b.assign(b.read(index),b.integer(1)));
    counts.body.statements.push_back(b.loop(index,b.length(b.read(labels)),list(when(b.binary("<>",integer_item(labels,b.read(index)),b.read(last),Type::boolean),list(increment(classes),b.assign(b.read(last),integer_item(labels,b.read(index))))),increment(index))));
    counts.body.statements.push_back(guard(b.binary("<>",b.read(classes),b.integer(2),Type::boolean),b.builtin("$metrics_binary_only")));
    counts.body.statements.push_back(b.assign(b.read(positive),b.read(last)));
    for(auto slot:{tp,fp,fn,tn})counts.body.statements.push_back(b.assign(b.read(slot),b.integer(0)));
    counts.body.statements.push_back(loop(index,b.read(count),list(choose(b.binary("=",integer_item(truth,b.read(index)),b.read(positive),Type::boolean),
        list(choose(b.binary("=",integer_item(prediction,b.read(index)),b.read(positive),Type::boolean),list(increment(tp)),list(increment(fn)))),
        list(choose(b.binary("=",integer_item(prediction,b.read(index)),b.read(positive),Type::boolean),list(increment(fp)),list(increment(tn))))))));
    counts.body.statements.push_back(b.assign(b.read(output),array(indices,b.integer(4))));
    for(const auto& [slot,field]:{std::pair{tp,0},std::pair{fp,1},std::pair{fn,2},std::pair{tn,3}})counts.body.statements.push_back(b.assign(integer_item(output,b.integer(field)),b.read(slot)));
    counts.body.statements.push_back(b.returned(b.read(output)));const auto counts_id=b.add(std::move(counts));
    for(const std::string name:{"precision","recall","f1","specificity","balancedaccuracy"}){
        auto routine=b.routine(name,Type::real,{{indices,"yTrue"},{indices,"yPred"}},false);
        const auto values=b.local(routine,indices),p=b.local(routine,Type::real),r=b.local(routine,Type::real),s=b.local(routine,Type::real);
        auto call=b.node(hir::ExprKind::user_call,indices);call->local=counts_id;call->arguments=args(b.read(routine.signature.parameters[0].local),b.read(routine.signature.parameters[1].local));routine.body.statements.push_back(b.assign(b.read(values),std::move(call)));
        const auto ratio=[&](std::size_t target,int numerator,int other){
            routine.body.statements.push_back(b.assign(b.read(target),number(0)));
            auto denominator=[&]{return b.binary("+",integer_item(values,b.integer(numerator)),integer_item(values,b.integer(other)),Type::integer);};
            routine.body.statements.push_back(when(b.binary("<>",denominator(),b.integer(0),Type::boolean),list(b.assign(b.read(target),b.binary("/",real(integer_item(values,b.integer(numerator))),real(denominator()),Type::real)))));
        };
        if(name=="precision" || name=="f1")ratio(p,0,1);
        if(name=="recall" || name=="f1" || name=="balancedaccuracy")ratio(r,0,2);
        if(name=="specificity" || name=="balancedaccuracy")ratio(s,3,1);
        if(name=="f1"){
            routine.body.statements.push_back(when(b.binary("=",b.binary("+",b.read(p),b.read(r),Type::real),number(0),Type::boolean),list(b.returned(number(0)))));
            routine.body.statements.push_back(b.returned(b.binary("/",b.binary("*",b.binary("*",number(2),b.read(p),Type::real),b.read(r),Type::real),b.binary("+",b.read(p),b.read(r),Type::real),Type::real)));
        }else if(name=="balancedaccuracy")routine.body.statements.push_back(b.returned(b.binary("/",b.binary("+",b.read(r),b.read(s),Type::real),number(2),Type::real)));
        else routine.body.statements.push_back(b.returned(b.read(name=="precision" ? p : name=="recall" ? r : s)));
        result[name]=b.add(std::move(routine));
    }
    auto averaged=make_metrics_multiclass_binding(module,types,at);result.insert(averaged.begin(),averaged.end());
    return result;
}
}
