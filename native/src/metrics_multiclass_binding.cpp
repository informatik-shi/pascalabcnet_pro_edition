#include "metrics_multiclass_binding.hpp"
#include "native_class_builder.hpp"
#include "sorting.hpp"

namespace abc {
std::map<std::string,std::size_t> make_metrics_multiclass_binding(hir::Module& module,MetricsLibraryTypes types,SourceLocation at){
    if(module.routines.size()+5>256 || module.locals.size()+130>4096)throw Error("E_LIMIT",at,"Multiclass Metrics helper limit exceeded","Превышен лимит помощников многоклассовых метрик");
    NativeClassBuilder b{module,at,types.vector,types.reals,Type::invalid,0,0};b.prefix="metrics";
    using Expr=NativeExpr;using Statements=std::vector<hir::Stmt>;
    const auto args=[](auto... items){std::vector<Expr> out;(out.push_back(std::move(items)),...);return out;};
    const auto list=[](auto... items){Statements out;(out.push_back(std::move(items)),...);return out;};
    const auto block=[&](Statements statements){hir::Stmt out;out.location=at;out.statements=std::move(statements);return out;};
    const auto when=[&](Expr condition,Statements body){hir::Stmt out;out.kind=hir::StmtKind::conditional;out.location=at;out.expression=std::move(condition);out.body=std::make_unique<hir::Stmt>(block(std::move(body)));return out;};
    const auto choose=[&](Expr condition,Statements yes,Statements no){auto out=when(std::move(condition),std::move(yes));out.alternative=std::make_unique<hir::Stmt>(block(std::move(no)));return out;};
    const auto increment=[&](std::size_t slot){return b.assign(b.read(slot),b.binary("+",b.read(slot),b.integer(1),Type::integer));};
    const auto loop=[&](std::size_t index,Expr end,Statements body){body.push_back(increment(index));return block(list(b.assign(b.read(index),b.integer(0)),b.loop(index,std::move(end),std::move(body))));};
    const auto item=[&](std::size_t values,Expr index){auto out=b.index(b.read(values),std::move(index));out->type=Type::integer;return out;};
    const auto cell=[&](std::size_t matrix,Expr row,Expr column){auto out=item(matrix,std::move(row));out->arguments=args(std::move(column));return out;};
    const auto real=[&](Expr value){auto out=b.node(hir::ExprKind::convert,Type::real);out->left=std::move(value);return out;};
    const auto number=[&](double value){return b.literal(Type::real,value);};
    const auto call=[&](std::size_t id,Type result,auto... values){auto out=b.node(hir::ExprKind::user_call,result);out->local=id;out->arguments=args(std::move(values)...);return out;};
    const auto allocate=[&](Type type,auto... counts){auto out=b.node(hir::ExprKind::array_new,type);out->arguments=args(std::move(counts)...);return out;};

    auto lookup=b.routine("class.index",Type::integer,{{types.indices,"labels"},{Type::integer,"label"}},false);
    const auto labels=lookup.signature.parameters[0].local,label=lookup.signature.parameters[1].local,low=b.local(lookup,Type::integer),high=b.local(lookup,Type::integer),middle=b.local(lookup,Type::integer);
    lookup.body.statements.push_back(b.assign(b.read(low),b.integer(0)));lookup.body.statements.push_back(b.assign(b.read(high),b.binary("-",b.length(b.read(labels)),b.integer(1),Type::integer)));
    hir::Stmt searching;searching.kind=hir::StmtKind::loop;searching.location=at;searching.expression=b.binary("<=",b.read(low),b.read(high),Type::boolean);
    searching.body=std::make_unique<hir::Stmt>(block(list(
        b.assign(b.read(middle),b.binary("+",b.read(low),b.binary("div",b.binary("-",b.read(high),b.read(low),Type::integer),b.integer(2),Type::integer),Type::integer)),
        when(b.binary("=",item(labels,b.read(middle)),b.read(label),Type::boolean),list(b.returned(b.read(middle)))),
        choose(b.binary("<",b.read(label),item(labels,b.read(middle)),Type::boolean),list(b.assign(b.read(high),b.binary("-",b.read(middle),b.integer(1),Type::integer))),list(b.assign(b.read(low),b.binary("+",b.read(middle),b.integer(1),Type::integer)))))));
    lookup.body.statements.push_back(std::move(searching));lookup.body.statements.push_back(b.call(b.builtin("$metrics_label",args(real(b.read(label))))));lookup.body.statements.push_back(b.returned(b.integer(0)));const auto lookup_id=b.add(std::move(lookup));

    auto data=b.routine("confusion.data",types.confusion_data,{{types.indices,"yTrue"},{types.indices,"yPred"}},false);
    const auto truth=data.signature.parameters[0].local,prediction=data.signature.parameters[1].local;
    const auto count=b.local(data,Type::integer),index=b.local(data,Type::integer),all=b.local(data,types.indices),classes=b.local(data,Type::integer),last=b.local(data,Type::integer),distinct=b.local(data,types.indices),matrix=b.local(data,types.class_matrix),row=b.local(data,Type::integer),column=b.local(data,Type::integer);
    for(const auto& [slot,role]:{std::pair{truth,0},std::pair{prediction,1}})data.body.statements.push_back(when(b.binary("=",b.read(slot),b.node(hir::ExprKind::default_value,types.indices),Type::boolean),list(b.call(b.builtin("$metrics_nil",args(b.integer(role)))))));
    data.body.statements.push_back(b.assign(b.read(count),b.length(b.read(truth))));data.body.statements.push_back(b.call(b.builtin("$ml_vector_lengths",args(b.read(count),b.length(b.read(prediction))))));
    data.body.statements.push_back(when(b.binary("=",b.read(count),b.integer(0),Type::boolean),list(b.call(b.builtin("$metrics_empty",args(b.text(u"ConfusionMatrix")))))));
    data.body.statements.push_back(b.assign(b.read(all),allocate(types.indices,b.binary("*",b.read(count),b.integer(2),Type::integer))));
    data.body.statements.push_back(loop(index,b.read(count),list(b.assign(item(all,b.read(index)),item(truth,b.read(index))),b.assign(item(all,b.binary("+",b.read(index),b.read(count),Type::integer)),item(prediction,b.read(index))))));
    auto sorted=b.node(hir::ExprKind::sort_call,Type::unit);sorted->left=b.read(all);sorted->operation_type=types.indices;sorted->local=static_cast<unsigned>(SortMethod::system_default);data.body.statements.push_back(b.call(std::move(sorted)));
    data.body.statements.push_back(b.assign(b.read(classes),b.integer(1)));data.body.statements.push_back(b.assign(b.read(last),item(all,b.integer(0))));data.body.statements.push_back(b.assign(b.read(index),b.integer(1)));
    data.body.statements.push_back(b.loop(index,b.length(b.read(all)),list(when(b.binary("<>",item(all,b.read(index)),b.read(last),Type::boolean),list(b.assign(b.read(last),item(all,b.read(index))),b.assign(item(all,b.read(classes)),b.read(last)),increment(classes))),increment(index))));
    data.body.statements.push_back(b.assign(b.read(distinct),allocate(types.indices,b.read(classes))));data.body.statements.push_back(loop(index,b.read(classes),list(b.assign(item(distinct,b.read(index)),item(all,b.read(index))))));
    data.body.statements.push_back(b.assign(b.read(matrix),allocate(types.class_matrix,b.read(classes),b.read(classes))));
    data.body.statements.push_back(loop(index,b.read(count),list(b.assign(b.read(row),call(lookup_id,Type::integer,b.read(distinct),item(truth,b.read(index)))),b.assign(b.read(column),call(lookup_id,Type::integer,b.read(distinct),item(prediction,b.read(index)))),b.assign(cell(matrix,b.read(row),b.read(column)),b.binary("+",cell(matrix,b.read(row),b.read(column)),b.integer(1),Type::integer)))));
    auto pair=b.node(hir::ExprKind::tuple_literal,types.confusion_data);pair->arguments=args(b.read(matrix),b.read(distinct));data.body.statements.push_back(b.returned(std::move(pair)));const auto data_id=b.add(std::move(data));

    std::map<std::string,std::size_t> result;result["$confusion.data"]=data_id;
    for(const std::string name:{"precision","recall","f1"}){
        auto routine=b.routine(name+".averaging",Type::real,{{types.indices,"yTrue"},{types.indices,"yPred"},{types.averaging,"avg"}},false);
        const auto average=routine.signature.parameters[2].local,curve=b.local(routine,types.confusion_data),matrix=b.local(routine,types.class_matrix),count=b.local(routine,Type::integer),c=b.local(routine,Type::integer),j=b.local(routine,Type::integer);
        const auto tp=b.local(routine,Type::integer),fp=b.local(routine,Type::integer),fn=b.local(routine,Type::integer),support=b.local(routine,Type::integer),total=b.local(routine,Type::integer),tp_sum=b.local(routine,Type::integer),fp_sum=b.local(routine,Type::integer),fn_sum=b.local(routine,Type::integer);
        const auto sum=b.local(routine,Type::real),p=b.local(routine,Type::real),r=b.local(routine,Type::real),metric=b.local(routine,Type::real);
        routine.body.statements.push_back(b.assign(b.read(curve),call(data_id,types.confusion_data,b.read(routine.signature.parameters[0].local),b.read(routine.signature.parameters[1].local))));
        auto field=b.node(hir::ExprKind::field,types.class_matrix);field->left=b.read(curve);field->local=0;routine.body.statements.push_back(b.assign(b.read(matrix),std::move(field)));
        auto dimension=b.node(hir::ExprKind::array_query,Type::integer);dimension->left=b.read(matrix);dimension->right=b.integer(0);dimension->local=static_cast<unsigned>(ArrayQuery::length);routine.body.statements.push_back(b.assign(b.read(count),std::move(dimension)));
        for(int mode=0;mode<3;++mode){
            Statements body;
            if(mode==1){for(auto slot:{tp_sum,fp_sum,fn_sum})body.push_back(b.assign(b.read(slot),b.integer(0)));}
            else {body.push_back(b.assign(b.read(sum),number(0)));if(mode==2)body.push_back(b.assign(b.read(total),b.integer(0)));}
            Statements steps;steps.push_back(b.assign(b.read(tp),cell(matrix,b.read(c),b.read(c))));
            const bool need_fp=name!="recall",need_fn=name!="precision" || mode==2;
            if(need_fp)steps.push_back(b.assign(b.read(fp),b.integer(0)));if(need_fn)steps.push_back(b.assign(b.read(fn),b.integer(0)));
            Statements scan;
            if(need_fp)scan.push_back(b.assign(b.read(fp),b.binary("+",b.read(fp),cell(matrix,b.read(j),b.read(c)),Type::integer)));
            if(need_fn)scan.push_back(b.assign(b.read(fn),b.binary("+",b.read(fn),cell(matrix,b.read(c),b.read(j)),Type::integer)));
            steps.push_back(loop(j,b.read(count),list(when(b.binary("<>",b.read(j),b.read(c),Type::boolean),std::move(scan)))));
            const auto denominator=[&](std::size_t other){return b.binary("+",b.read(tp),b.read(other),Type::integer);};
            const auto compute=[&]{
                Statements calculation;
                if(name!="recall"){calculation.push_back(b.assign(b.read(p),number(0)));calculation.push_back(when(b.binary("<>",denominator(fp),b.integer(0),Type::boolean),list(b.assign(b.read(p),b.binary("/",real(b.read(tp)),real(denominator(fp)),Type::real)))));}
                if(name!="precision"){calculation.push_back(b.assign(b.read(r),number(0)));calculation.push_back(when(b.binary("<>",denominator(fn),b.integer(0),Type::boolean),list(b.assign(b.read(r),b.binary("/",real(b.read(tp)),real(denominator(fn)),Type::real)))));}
                if(name=="f1"){
                    calculation.push_back(b.assign(b.read(metric),number(0)));
                    calculation.push_back(when(b.binary("<>",b.binary("+",b.read(p),b.read(r),Type::real),number(0),Type::boolean),list(b.assign(b.read(metric),b.binary("/",b.binary("*",b.binary("*",number(2),b.read(p),Type::real),b.read(r),Type::real),b.binary("+",b.read(p),b.read(r),Type::real),Type::real)))));
                }else calculation.push_back(b.assign(b.read(metric),b.read(name=="precision" ? p : r)));
                return calculation;
            };
            if(mode==1){
                steps.push_back(b.assign(b.read(tp_sum),b.binary("+",b.read(tp_sum),b.read(tp),Type::integer)));
                if(need_fp)steps.push_back(b.assign(b.read(fp_sum),b.binary("+",b.read(fp_sum),b.read(fp),Type::integer)));
                if(need_fn)steps.push_back(b.assign(b.read(fn_sum),b.binary("+",b.read(fn_sum),b.read(fn),Type::integer)));
            }else if(mode==2){
                steps.push_back(b.assign(b.read(support),denominator(fn)));auto contribution=compute();
                contribution.push_back(b.assign(b.read(sum),b.binary("+",b.read(sum),b.binary("*",b.read(metric),real(b.read(support)),Type::real),Type::real)));
                contribution.push_back(b.assign(b.read(total),b.binary("+",b.read(total),b.read(support),Type::integer)));
                steps.push_back(when(b.binary("<>",b.read(support),b.integer(0),Type::boolean),std::move(contribution)));
            }else {auto calculation=compute();for(auto& step:calculation)steps.push_back(std::move(step));steps.push_back(b.assign(b.read(sum),b.binary("+",b.read(sum),b.read(metric),Type::real)));}
            body.push_back(loop(c,b.read(count),std::move(steps)));
            if(mode==1){
                auto numerator=name=="f1" ? b.binary("*",b.integer(2),b.read(tp_sum),Type::integer) : b.read(tp_sum);
                auto divisor=name=="f1" ? b.binary("+",b.binary("+",b.binary("*",b.integer(2),b.read(tp_sum),Type::integer),b.read(fp_sum),Type::integer),b.read(fn_sum),Type::integer) : b.binary("+",b.read(tp_sum),b.read(name=="precision" ? fp_sum : fn_sum),Type::integer);
                auto zero=name=="f1" ? b.binary("=",b.read(tp_sum),b.integer(0),Type::boolean) : b.binary("=",b.binary("+",b.read(tp_sum),b.read(name=="precision" ? fp_sum : fn_sum),Type::integer),b.integer(0),Type::boolean);
                body.push_back(when(std::move(zero),list(b.returned(number(0)))));body.push_back(b.returned(b.binary("/",real(std::move(numerator)),real(std::move(divisor)),Type::real)));
            }else {if(mode==2)body.push_back(when(b.binary("=",b.read(total),b.integer(0),Type::boolean),list(b.returned(number(0)))));body.push_back(b.returned(b.binary("/",b.read(sum),real(b.read(mode==2 ? total : count)),Type::real)));}
            auto value=b.literal(types.averaging,EnumValue{types.averaging,mode});routine.body.statements.push_back(when(b.binary("=",b.read(average),std::move(value),Type::boolean),std::move(body)));
        }
        routine.body.statements.push_back(b.returned(number(0)));result[name+".averaging"]=b.add(std::move(routine));
    }
    return result;
}
}
