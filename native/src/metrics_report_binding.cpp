#include "metrics_report_binding.hpp"
#include "native_class_builder.hpp"

namespace abc {
std::size_t make_metrics_report_binding(hir::Module& module,MetricsReportTypes types,SourceLocation at){
    if(module.routines.size()+1>256 || module.locals.size()+32>4096)throw Error("E_LIMIT",at,"ClassificationReport helper limit exceeded","Превышен лимит помощников ClassificationReport");
    NativeClassBuilder b{module,at,types.confusion,types.values,types.builder,0,0};b.prefix="metrics";
    using Expr=NativeExpr;using Statements=std::vector<hir::Stmt>;
    const auto args=[](auto... items){std::vector<Expr> out;(out.push_back(std::move(items)),...);return out;};
    const auto list=[](auto... items){Statements out;(out.push_back(std::move(items)),...);return out;};
    const auto block=[&](Statements statements){hir::Stmt out;out.location=at;out.statements=std::move(statements);return out;};
    const auto when=[&](Expr condition,Statements body){hir::Stmt out;out.kind=hir::StmtKind::conditional;out.location=at;out.expression=std::move(condition);out.body=std::make_unique<hir::Stmt>(block(std::move(body)));return out;};
    const auto loop=[&](std::size_t index,Expr end,Statements body){body.push_back(b.assign(b.read(index),b.binary("+",b.read(index),b.integer(1),Type::integer)));return block(list(b.assign(b.read(index),b.integer(0)),b.loop(index,std::move(end),std::move(body))));};
    const auto call=[&](std::size_t id,Type type,auto... values){auto out=b.node(hir::ExprKind::user_call,type);out->local=id;out->arguments=args(std::move(values)...);return out;};
    const auto array=[&](Type type,auto... counts){auto out=b.node(hir::ExprKind::array_new,type);out->arguments=args(std::move(counts)...);return out;};
    const auto item=[&](std::size_t values,Expr position,Type type){auto out=b.index(b.read(values),std::move(position));out->type=type;return out;};
    const auto scalar=[&](Expr value,Expr format){auto out=b.node(hir::ExprKind::encoding_call,Type::string);out->operation_type=types.builder;out->local=static_cast<unsigned>(StringBuilderMethod::scalar_text)|(static_cast<std::size_t>(value->type)<<8U);out->arguments=args(std::move(value),std::move(format));return out;};
    const auto integer_text=[&](Expr value){return scalar(std::move(value),b.literal(Type::string,NilString{}));};
    // Report values are finite nonnegative ratios. Source custom "0.00" and
    // fixed F2 have the same digits and decimal separator in this domain.
    const auto real_text=[&](Expr value){return scalar(std::move(value),b.text(u"F2"));};
    auto routine=b.routine("classificationreport",Type::string,{{types.indices,"yTrue"},{types.indices,"yPred"}},false);
    const auto truth=routine.signature.parameters[0].local,prediction=routine.signature.parameters[1].local;
    const auto cm=b.local(routine,types.confusion),count=b.local(routine,Type::integer),rows=b.local(routine,Type::integer),names=b.local(routine,types.strings),values=b.local(routine,types.values),supports=b.local(routine,types.indices),i=b.local(routine,Type::integer),buffer=b.local(routine,types.builder),total_width=b.local(routine,Type::integer),text=b.local(routine,Type::string);
    std::array<std::size_t,5> widths;for(auto& width:widths)width=b.local(routine,Type::integer);
    const auto name=[&](Expr row){return item(names,std::move(row),Type::string);};
    const auto support=[&](Expr row){return item(supports,std::move(row),Type::integer);};
    const auto cell=[&](Expr row,int column){auto out=item(values,std::move(row),Type::real);out->arguments=args(b.integer(column));return out;};
    auto created=b.node(hir::ExprKind::class_construct,types.confusion);created->local=types.constructor;created->arguments=args(b.read(truth),b.read(prediction));routine.body.statements.push_back(b.assign(b.read(cm),std::move(created)));
    routine.body.statements.push_back(b.assign(b.read(count),call(types.class_count,Type::integer,b.read(cm))));
    routine.body.statements.push_back(b.assign(b.read(rows),b.binary("+",b.read(count),b.integer(2),Type::integer)));
    routine.body.statements.push_back(b.assign(b.read(names),array(types.strings,b.read(rows))));routine.body.statements.push_back(b.assign(b.read(values),array(types.values,b.read(rows),b.integer(3))));routine.body.statements.push_back(b.assign(b.read(supports),array(types.indices,b.read(rows))));
    Statements collect;collect.push_back(b.assign(name(b.read(i)),call(types.class_name,Type::string,b.read(cm),b.read(i))));
    for(int column=0;column<3;++column)collect.push_back(b.assign(cell(b.read(i),column),call(column==0 ? types.precision : column==1 ? types.recall : types.f1,Type::real,b.read(cm),b.read(i))));
    collect.push_back(b.assign(support(b.read(i)),b.binary("+",call(types.tp,Type::integer,b.read(cm),b.read(i)),call(types.fn,Type::integer,b.read(cm),b.read(i)),Type::integer)));
    routine.body.statements.push_back(loop(i,b.read(count),std::move(collect)));
    for(int group=0;group<2;++group){const auto row=[&]{return b.binary("+",b.read(count),b.integer(group),Type::integer);};routine.body.statements.push_back(b.assign(name(row()),b.text(group ? u"weighted avg" : u"macro avg")));
        for(int column=0;column<3;++column)routine.body.statements.push_back(b.assign(cell(row(),column),call(types.averaged[column],Type::real,b.read(truth),b.read(prediction),b.literal(types.averaging,EnumValue{types.averaging,group ? 2 : 0}))));
        routine.body.statements.push_back(b.assign(support(row()),b.length(b.read(truth))));
    }
    const std::array<std::u16string,5> headers{u"class",u"precision",u"recall",u"f1-score",u"support"};for(int column=0;column<5;++column)routine.body.statements.push_back(b.assign(b.read(widths[column]),b.integer(static_cast<int>(headers[column].size()))));
    Statements measure;for(int column=0;column<5;++column){auto value=column==0 ? name(b.read(i)) : column==4 ? integer_text(support(b.read(i))) : real_text(cell(b.read(i),column-1));measure.push_back(b.assign(b.read(text),std::move(value)));measure.push_back(when(b.binary(">",b.builtin("length",args(b.read(text))),b.read(widths[column]),Type::boolean),list(b.assign(b.read(widths[column]),b.builtin("length",args(b.read(text)))))));}
    routine.body.statements.push_back(loop(i,b.read(rows),std::move(measure)));
    routine.body.statements.push_back(b.assign(b.read(buffer),b.resource(StringBuilderMethod::create_empty)));
    const auto append=[&](Expr value,int column){return b.append(buffer,b.builtin("$string_padleft",args(std::move(value),b.read(widths[column]))));};
    const auto newline=[&]{return b.call(b.resource(StringBuilderMethod::append_line,args(b.read(buffer))));};
    for(int column=0;column<5;++column){if(column)routine.body.statements.push_back(b.append(buffer,b.text(u"  ")));routine.body.statements.push_back(append(b.text(headers[column]),column));}routine.body.statements.push_back(newline());
    routine.body.statements.push_back(b.assign(b.read(total_width),b.integer(8)));for(const auto width:widths)routine.body.statements.push_back(b.assign(b.read(total_width),b.binary("+",b.read(total_width),b.read(width),Type::integer)));
    routine.body.statements.push_back(b.append(buffer,b.builtin("stringofchar",args(b.literal(Type::character,u'-'),b.read(total_width)))));routine.body.statements.push_back(newline());
    Statements printed;printed.push_back(when(b.binary("=",b.read(i),b.read(count),Type::boolean),list(newline())));
    for(int column=0;column<5;++column){if(column)printed.push_back(b.append(buffer,b.text(u"  ")));auto value=column==0 ? name(b.read(i)) : column==4 ? integer_text(support(b.read(i))) : real_text(cell(b.read(i),column-1));printed.push_back(append(std::move(value),column));}printed.push_back(newline());routine.body.statements.push_back(loop(i,b.read(rows),std::move(printed)));
    routine.body.statements.push_back(b.returned(b.resource(StringBuilderMethod::text,args(b.read(buffer)))));return b.add(std::move(routine));
}
}
