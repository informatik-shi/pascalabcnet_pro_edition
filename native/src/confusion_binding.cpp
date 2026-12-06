#include "confusion_binding.hpp"
#include "confusion_format_binding.hpp"
#include "native_class_builder.hpp"
#include "dictionary.hpp"
#include <tuple>

namespace abc {
ClassLibraryBinding make_confusion_binding(hir::Module& module,Type owner,ConfusionLibraryTypes types,SourceLocation at){
    if(module.routines.size()+40>256 || module.locals.size()+250>4096)throw Error("E_LIMIT",at,"ConfusionMatrix helper limit exceeded","Превышен лимит помощников ConfusionMatrix");
    NativeClassBuilder b{module,at,owner,types.matrix,types.builder,0,0};b.prefix="confusionmatrix";ClassLibraryBinding result;result.owner=owner;
    using Expr=NativeExpr;using Statements=std::vector<hir::Stmt>;
    const auto args=[](auto... items){std::vector<Expr> out;(out.push_back(std::move(items)),...);return out;};
    const auto list=[](auto... items){Statements out;(out.push_back(std::move(items)),...);return out;};
    const auto block=[&](Statements statements){hir::Stmt out;out.location=at;out.statements=std::move(statements);return out;};
    const auto when=[&](Expr condition,Statements body){hir::Stmt out;out.kind=hir::StmtKind::conditional;out.location=at;out.expression=std::move(condition);out.body=std::make_unique<hir::Stmt>(block(std::move(body)));return out;};
    const auto increment=[&](std::size_t slot){return b.assign(b.read(slot),b.binary("+",b.read(slot),b.integer(1),Type::integer));};
    const auto loop=[&](std::size_t index,Expr end,Statements body){body.push_back(increment(index));return block(list(b.assign(b.read(index),b.integer(0)),b.loop(index,std::move(end),std::move(body))));};
    const auto field=[&](std::size_t self,std::size_t slot,Type type){auto out=b.node(hir::ExprKind::field,type);out->left=b.read(self);out->local=slot;return out;};
    const auto count=[&](std::size_t self){return field(self,1,Type::integer);};
    const auto label=[&](std::size_t self,Expr index){auto out=b.index(field(self,2,types.indices),std::move(index));out->type=Type::integer;return out;};
    const auto cell=[&](std::size_t self,Expr row,Expr column){auto out=b.index(b.data(self),std::move(row));out->arguments=args(std::move(column));out->type=Type::integer;return out;};
    const auto real=[&](Expr value){auto out=b.node(hir::ExprKind::convert,Type::real);out->left=std::move(value);return out;};
    const auto number=[&](double value){return b.literal(Type::real,value);};
    const auto call=[&](std::size_t id,Type type,auto... values){auto out=b.node(hir::ExprKind::user_call,type);out->local=id;out->arguments=args(std::move(values)...);return out;};
    const auto dictionary=[&](DictionaryMethod method,auto... values){auto out=b.node(hir::ExprKind::dictionary_call,dictionary_result(module.types,types.dictionary,Type::invalid,method));out->operation_type=types.dictionary;out->local=static_cast<unsigned>(method)|(static_cast<std::size_t>(Type::invalid)<<8U);out->arguments=args(std::move(values)...);return out;};
    const auto scalar_text=[&](Expr value,Expr format){auto out=b.node(hir::ExprKind::encoding_call,Type::string);out->operation_type=types.builder;out->local=static_cast<unsigned>(StringBuilderMethod::scalar_text)|(static_cast<std::size_t>(value->type)<<8U);out->arguments=args(std::move(value),std::move(format));return out;};
    const auto add=[&](std::string name,hir::RoutineBody body){const auto id=b.add(std::move(body));result.methods[std::move(name)]=id;return id;};
    const auto property=[&](std::string name,std::string display,Type type,std::size_t getter){result.properties.push_back({owner,std::move(name),type,getter,{},{},MemberAccess::public_member,false,std::move(display)});};
    for(bool names:{false,true}){
        std::vector<std::pair<Type,std::string>> parameters{{types.indices,"yTrue"},{types.indices,"yPred"}};if(names)parameters.emplace_back(types.strings,"classNames");
        auto routine=b.routine(names ? "construct.names" : "construct",Type::unit,std::move(parameters));routine.signature.constructor=true;
        const auto self=routine.signature.parameters[0].local,data=b.local(routine,types.data),index=b.local(routine,Type::integer);
        routine.body.statements.push_back(b.assign(b.read(data),call(types.data_routine,types.data,b.read(routine.signature.parameters[1].local),b.read(routine.signature.parameters[2].local))));
        for(const auto& [tuple_slot,object_slot,type]:{std::tuple{0U,0U,types.matrix},std::tuple{1U,2U,types.indices}}){auto item=b.node(hir::ExprKind::field,type);item->left=b.read(data);item->local=tuple_slot;routine.body.statements.push_back(b.assign(field(self,object_slot,type),std::move(item)));}
        routine.body.statements.push_back(b.assign(count(self),b.length(field(self,2,types.indices))));
        routine.body.statements.push_back(b.assign(field(self,4,types.dictionary),dictionary(DictionaryMethod::construct_capacity,count(self))));
        routine.body.statements.push_back(loop(index,count(self),list(b.call(dictionary(DictionaryMethod::add,field(self,4,types.dictionary),label(self,b.read(index)),b.read(index))))));
        if(names){const auto values=routine.signature.parameters[3].local;auto copied=b.node(hir::ExprKind::array_copy,types.strings);copied->left=b.read(values);
            routine.body.statements.push_back(when(b.binary("<>",b.read(values),b.node(hir::ExprKind::default_value,types.strings),Type::boolean),list(
                when(b.binary("<>",b.length(b.read(values)),count(self),Type::boolean),list(b.call(b.builtin("$metrics_names_size",args(b.length(b.read(values)),count(self)))))),b.assign(field(self,3,types.strings),std::move(copied)))));
        }
        result.constructors.push_back(b.add(std::move(routine)));
    }
    auto range=b.routine("ensure.index",Type::unit,{{Type::integer,"c"}});range.signature.access=MemberAccess::private_member;
    const auto range_self=range.signature.parameters[0].local,c=range.signature.parameters[1].local;
    range.body.statements.push_back(when(b.binary("or",b.binary("<",b.read(c),b.integer(0),Type::boolean),b.binary(">=",b.read(c),count(range_self),Type::boolean),Type::boolean),list(b.call(b.builtin("$metrics_class_range",args(b.read(c)))))));const auto range_id=b.add(std::move(range));
    auto binary=b.routine("ensure.binary",Type::unit,{});binary.signature.access=MemberAccess::private_member;binary.body.statements.push_back(when(b.binary("<>",count(binary.signature.parameters[0].local),b.integer(2),Type::boolean),list(b.call(b.builtin("$metrics_binary_only")))));const auto binary_id=b.add(std::move(binary));
    for(int kind=0;kind<3;++kind){auto getter=b.routine(kind==0 ? "labels" : kind==1 ? "classcount" : "matrix",kind==0 ? types.indices : kind==1 ? Type::integer : types.matrix,{});const auto self=getter.signature.parameters[0].local;
        getter.body.statements.push_back(b.returned(kind==0 ? field(self,2,types.indices) : kind==1 ? count(self) : b.copied(b.data(self))));const auto id=b.add(std::move(getter));
        property(kind==0 ? "labels" : kind==1 ? "classcount" : "matrix",kind==0 ? "Labels" : kind==1 ? "ClassCount" : "Matrix",kind==0 ? types.indices : kind==1 ? Type::integer : types.matrix,id);
    }
    auto get_label=b.routine("getlabel",Type::integer,{{Type::integer,"c"}});auto self=get_label.signature.parameters[0].local;auto index=get_label.signature.parameters[1].local;
    get_label.body.statements.push_back(b.call(call(range_id,Type::unit,b.read(self),b.read(index))));get_label.body.statements.push_back(b.returned(label(self,b.read(index))));add("getlabel",std::move(get_label));
    auto display=b.routine("getclassdisplayname",Type::string,{{Type::integer,"i"}});self=display.signature.parameters[0].local;index=display.signature.parameters[1].local;
    display.body.statements.push_back(b.call(call(range_id,Type::unit,b.read(self),b.read(index))));auto named=b.index(field(self,3,types.strings),b.read(index));named->type=Type::string;
    display.body.statements.push_back(when(b.binary("and",b.binary("<>",field(self,3,types.strings),b.node(hir::ExprKind::default_value,types.strings),Type::boolean),b.binary("<",b.read(index),b.length(field(self,3,types.strings)),Type::boolean),Type::boolean),list(b.returned(std::move(named)))));
    display.body.statements.push_back(b.returned(scalar_text(label(self,b.read(index)),b.literal(Type::string,NilString{}))));const auto display_id=add("getclassdisplayname",std::move(display));
    auto get_index=b.routine("getindex",Type::integer,{{Type::integer,"labl"}});self=get_index.signature.parameters[0].local;index=get_index.signature.parameters[1].local;
    get_index.body.statements.push_back(when(b.binary("=",dictionary(DictionaryMethod::contains_key,field(self,4,types.dictionary),b.read(index)),b.literal(Type::boolean,false),Type::boolean),list(b.call(b.builtin("$metrics_label",args(real(b.read(index))))))));
    get_index.body.statements.push_back(b.returned(dictionary(DictionaryMethod::get_item,field(self,4,types.dictionary),b.read(index))));add("getindex",std::move(get_index));
    std::size_t class_tp=0,class_fp=0,class_fn=0;
    for(int kind=0;kind<3;++kind){const std::string name=kind==0 ? "tpforclass" : kind==1 ? "fpforclass" : "fnforclass";auto routine=b.routine(name,Type::integer,{{Type::integer,"c"}});self=routine.signature.parameters[0].local;const auto c=routine.signature.parameters[1].local,j=b.local(routine,Type::integer),sum=b.local(routine,Type::integer);
        routine.body.statements.push_back(b.call(call(range_id,Type::unit,b.read(self),b.read(c))));
        if(kind==0)routine.body.statements.push_back(b.returned(cell(self,b.read(c),b.read(c))));
        else {routine.body.statements.push_back(b.assign(b.read(sum),b.integer(0)));routine.body.statements.push_back(loop(j,count(self),list(b.assign(b.read(sum),b.binary("+",b.read(sum),kind==1 ? cell(self,b.read(j),b.read(c)) : cell(self,b.read(c),b.read(j)),Type::integer)))));routine.body.statements.push_back(b.returned(b.binary("-",b.read(sum),cell(self,b.read(c),b.read(c)),Type::integer)));}
        const auto id=add(name,std::move(routine));if(kind==0)class_tp=id;else if(kind==1)class_fp=id;else class_fn=id;
    }
    std::size_t class_precision=0,class_recall=0;
    for(const std::string name:{"precisionforclass","recallforclass","f1forclass"}){
        auto routine=b.routine(name,Type::real,{{Type::integer,"c"}});self=routine.signature.parameters[0].local;const auto c=routine.signature.parameters[1].local;
        if(name=="f1forclass"){
            const auto p=b.local(routine,Type::real),r=b.local(routine,Type::real);routine.body.statements.push_back(b.assign(b.read(p),call(class_precision,Type::real,b.read(self),b.read(c))));routine.body.statements.push_back(b.assign(b.read(r),call(class_recall,Type::real,b.read(self),b.read(c))));
            routine.body.statements.push_back(when(b.binary("=",b.binary("+",b.read(p),b.read(r),Type::real),number(0),Type::boolean),list(b.returned(number(0)))));routine.body.statements.push_back(b.returned(b.binary("/",b.binary("*",b.binary("*",number(2),b.read(p),Type::real),b.read(r),Type::real),b.binary("+",b.read(p),b.read(r),Type::real),Type::real)));
        }else {const auto tp=b.local(routine,Type::integer),other=b.local(routine,Type::integer);routine.body.statements.push_back(b.assign(b.read(tp),call(class_tp,Type::integer,b.read(self),b.read(c))));routine.body.statements.push_back(b.assign(b.read(other),call(name=="precisionforclass" ? class_fp : class_fn,Type::integer,b.read(self),b.read(c))));auto denominator=[&]{return b.binary("+",b.read(tp),b.read(other),Type::integer);};routine.body.statements.push_back(when(b.binary("=",denominator(),b.integer(0),Type::boolean),list(b.returned(number(0)))));routine.body.statements.push_back(b.returned(b.binary("/",real(b.read(tp)),real(denominator()),Type::real)));}
        const auto id=add(name,std::move(routine));if(name=="precisionforclass")class_precision=id;else if(name=="recallforclass")class_recall=id;
    }
    for(const std::string name:{"tp","fp","fn","tn"}){auto getter=b.routine("binary."+name,Type::integer,{});self=getter.signature.parameters[0].local;getter.body.statements.push_back(b.call(call(binary_id,Type::unit,b.read(self))));getter.body.statements.push_back(b.returned(cell(self,b.integer(name=="tp" || name=="fn" ? 1 : 0),b.integer(name=="tp" || name=="fp" ? 1 : 0))));const auto id=b.add(std::move(getter));property(name,name=="tp" ? "TP" : name=="fp" ? "FP" : name=="fn" ? "FN" : "TN",Type::integer,id);}
    auto accuracy=b.routine("accuracy",Type::real,{});self=accuracy.signature.parameters[0].local;const auto i=b.local(accuracy,Type::integer),j=b.local(accuracy,Type::integer),total=b.local(accuracy,Type::integer),correct=b.local(accuracy,Type::integer);
    accuracy.body.statements.push_back(b.assign(b.read(total),b.integer(0)));accuracy.body.statements.push_back(b.assign(b.read(correct),b.integer(0)));accuracy.body.statements.push_back(loop(i,count(self),list(loop(j,count(self),list(b.assign(b.read(total),b.binary("+",b.read(total),cell(self,b.read(i),b.read(j)),Type::integer)),when(b.binary("=",b.read(i),b.read(j),Type::boolean),list(b.assign(b.read(correct),b.binary("+",b.read(correct),cell(self,b.read(i),b.read(j)),Type::integer)))))))));
    accuracy.body.statements.push_back(when(b.binary("=",b.read(total),b.integer(0),Type::boolean),list(b.returned(number(0)))));accuracy.body.statements.push_back(b.returned(b.binary("/",real(b.read(correct)),real(b.read(total)),Type::real)));add("accuracy",std::move(accuracy));
    std::size_t precision=0,recall=0,specificity=0;
    for(const std::string name:{"precision","recall","f1","specificity","balancedaccuracy"}){
        auto routine=b.routine(name,Type::real,{});self=routine.signature.parameters[0].local;routine.body.statements.push_back(b.call(call(binary_id,Type::unit,b.read(self))));
        if(name=="f1" || name=="balancedaccuracy"){
            const auto a=b.local(routine,Type::real),r=b.local(routine,Type::real);routine.body.statements.push_back(b.assign(b.read(a),call(name=="f1" ? precision : recall,Type::real,b.read(self))));routine.body.statements.push_back(b.assign(b.read(r),call(name=="f1" ? recall : specificity,Type::real,b.read(self))));
            if(name=="f1"){routine.body.statements.push_back(when(b.binary("=",b.binary("+",b.read(a),b.read(r),Type::real),number(0),Type::boolean),list(b.returned(number(0)))));routine.body.statements.push_back(b.returned(b.binary("/",b.binary("*",b.binary("*",number(2),b.read(a),Type::real),b.read(r),Type::real),b.binary("+",b.read(a),b.read(r),Type::real),Type::real)));}
            else routine.body.statements.push_back(b.returned(b.binary("/",b.binary("+",b.read(a),b.read(r),Type::real),number(2),Type::real)));
        }else {const auto tp=b.local(routine,Type::integer),other=b.local(routine,Type::integer);routine.body.statements.push_back(b.assign(b.read(tp),cell(self,b.integer(name=="specificity" ? 0 : 1),b.integer(name=="specificity" ? 0 : 1))));routine.body.statements.push_back(b.assign(b.read(other),cell(self,b.integer(name=="recall" ? 1 : 0),b.integer(name=="recall" ? 0 : 1))));auto denominator=[&]{return b.binary("+",b.read(tp),b.read(other),Type::integer);};routine.body.statements.push_back(when(b.binary("=",denominator(),b.integer(0),Type::boolean),list(b.returned(number(0)))));routine.body.statements.push_back(b.returned(b.binary("/",real(b.read(tp)),real(denominator()),Type::real)));}
        const auto id=add(name,std::move(routine));if(name=="precision")precision=id;else if(name=="recall")recall=id;else if(name=="specificity")specificity=id;
    }
    append_confusion_format_binding(module,result,types,display_id,at);
    return result;
}
}
