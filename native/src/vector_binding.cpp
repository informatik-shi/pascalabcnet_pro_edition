#include "vector_binding.hpp"
#include "stdlib.hpp"
#include "string_builder.hpp"
#include "print.hpp"
#include <algorithm>

namespace abc {
namespace {
using Expr=std::unique_ptr<hir::Expr>;
struct Builder {
    hir::Module& module;SourceLocation at;Type owner,reals,builder;std::size_t format,state,initialize=0;
    Expr node(hir::ExprKind kind,Type type){auto value=std::make_unique<hir::Expr>();value->kind=kind;value->type=type;value->location=at;return value;}
    Expr read(std::size_t slot){auto value=node(hir::ExprKind::local,module.locals[slot].type);value->local=slot;return value;}
    Expr literal(Type type,Value data){auto value=node(hir::ExprKind::literal,type);value->value=std::move(data);return value;}
    Expr integer(std::int32_t n){return literal(Type::integer,n);}
    Expr text(std::u16string value){return literal(Type::string,std::move(value));}
    Expr data(std::size_t self){auto value=node(hir::ExprKind::field,reals);value->left=read(self);value->local=0;return value;}
    Expr index(Expr array,Expr position){auto value=node(hir::ExprKind::index,Type::real);value->left=std::move(array);value->right=std::move(position);return value;}
    Expr length(Expr array){auto value=node(hir::ExprKind::length,Type::integer);value->left=std::move(array);value->local=1;return value;}
    Expr binary(std::string operation,Expr left,Expr right,Type type){auto value=node(hir::ExprKind::binary,type);value->operation=std::move(operation);value->left=std::move(left);value->right=std::move(right);return value;}
    Expr builtin(std::string_view name,std::vector<Expr> arguments={}){
        const auto catalog=stdlib::signatures();const auto found=std::find_if(catalog.begin(),catalog.end(),[&](const auto& entry){return entry.name==name && entry.parameters.size()==arguments.size() && std::equal(entry.parameters.begin(),entry.parameters.end(),arguments.begin(),[](Type parameter,const auto& argument){return parameter==argument->type;});});
        if(found==catalog.end())throw Error("E_HIR",at,"Missing native vector helper","Отсутствует нативный помощник вектора");
        auto value=node(hir::ExprKind::call,found->result);value->local=static_cast<std::size_t>(found-catalog.begin());value->arguments=std::move(arguments);return value;
    }
    hir::Stmt assign(Expr target,Expr value){hir::Stmt result;result.kind=hir::StmtKind::assign;result.location=at;result.target=std::move(target);result.expression=std::move(value);return result;}
    hir::Stmt returned(Expr value){hir::Stmt result;result.kind=hir::StmtKind::return_stmt;result.location=at;result.expression=std::move(value);return result;}
    hir::Stmt call(Expr value){hir::Stmt result;result.kind=hir::StmtKind::call;result.location=at;result.expression=std::move(value);return result;}
    Expr resource(StringBuilderMethod method,std::vector<Expr> arguments={}){auto value=node(hir::ExprKind::encoding_call,string_builder_result(builder,method));value->operation_type=builder;value->local=static_cast<unsigned>(method);value->arguments=std::move(arguments);return value;}
    hir::Stmt append(std::size_t buffer,Expr text){std::vector<Expr> arguments;arguments.push_back(read(buffer));arguments.push_back(std::move(text));return call(resource(StringBuilderMethod::append_text,std::move(arguments)));}
    hir::Stmt initialize_call(){auto value=node(hir::ExprKind::user_call,Type::unit);value->local=initialize;return call(std::move(value));}
    std::size_t local(hir::RoutineBody& routine,Type type,std::string name="$vector"){
        const auto slot=module.locals.size();module.locals.push_back({std::move(name),type,false});routine.signature.locals.push_back(slot);return slot;
    }
    hir::RoutineBody routine(std::string name,Type result,std::vector<std::pair<Type,std::string>> parameters,bool instance=true){
        hir::RoutineBody value;value.signature.name="$stdlib.vector."+name;value.signature.result=result;value.signature.owner=instance ? owner : Type::invalid;value.body.location=at;
        if(instance){const auto self=local(value,owner,"$self");value.signature.parameters.push_back({self,owner,false,false,false,"self"});}
        for(const auto& [type,label]:parameters){const auto slot=local(value,type,label);value.signature.parameters.push_back({slot,type,false,false,false,label});}
        if(result!=Type::unit)value.signature.result_local=local(value,result,"$result");return value;
    }
    std::size_t add(hir::RoutineBody value){const auto id=module.routines.size();module.routines.push_back(std::move(value));return id;}
    Expr copied(Expr input){auto value=node(hir::ExprKind::array_copy,reals);value->left=std::move(input);return value;}
    void require_values(hir::RoutineBody& body,std::size_t values){
        hir::Stmt guard;guard.kind=hir::StmtKind::conditional;guard.location=at;guard.expression=binary("=",read(values),node(hir::ExprKind::default_value,module.locals[values].type),Type::boolean);guard.body=std::make_unique<hir::Stmt>(call(builtin("$vector_values_nil")));body.body.statements.push_back(std::move(guard));
    }
    hir::Stmt loop(std::size_t position,Expr limit,std::vector<hir::Stmt> statements){
        hir::Stmt result;result.kind=hir::StmtKind::loop;result.location=at;result.expression=binary("<",read(position),std::move(limit),Type::boolean);result.body=std::make_unique<hir::Stmt>();result.body->location=at;result.body->statements=std::move(statements);return result;
    }
};
}
VectorBinding make_vector_binding(hir::Module& module,Type owner,Type reals,Type integers,Type builder,VectorLibraryTypes callbacks,SourceLocation at){
    if(module.types.size()>=1024 || module.routines.size()+51>256 || module.locals.size()+230>4096)throw Error("E_LIMIT",at,"Vector binding resource limit exceeded","Превышен лимит ресурсов типа Vector");
    VectorBinding result;result.owner=owner;
    const auto format=module.locals.size();module.locals.push_back({"$static_field_"+std::string(vector_class_name)+"_$defaultformat",Type::string,true});const auto state=module.locals.size();module.locals.push_back({"$static_state_"+std::to_string(static_cast<unsigned>(result.owner)),Type::boolean,true});Builder b{module,at,result.owner,reals,builder,format,state};
    auto initializer=b.routine("initialize",Type::unit,{},false);initializer.signature.name="$initialize_static_"+std::to_string(static_cast<unsigned>(result.owner));hir::Stmt initialize;initialize.kind=hir::StmtKind::conditional;initialize.location=at;initialize.expression=b.binary("=",b.read(state),b.literal(Type::boolean,false),Type::boolean);initialize.body=std::make_unique<hir::Stmt>();initialize.body->statements.push_back(b.assign(b.read(state),b.literal(Type::boolean,true)));initialize.body->statements.push_back(b.assign(b.read(format),b.text(u"smart")));initializer.body.statements.push_back(std::move(initialize));b.initialize=b.add(std::move(initializer));module.static_classes.push_back({result.owner,state,b.initialize,{{"$defaultformat",format,MemberAccess::private_member}}});
    for(unsigned mode=0;mode<3;++mode){
        const auto input=mode==0 ? Type::integer : mode==1 ? reals : integers;auto body=b.routine("construct."+std::to_string(mode),Type::unit,{{input,mode==0 ? "n" : "values"}});body.signature.constructor=true;const auto self=body.signature.parameters[0].local,value=body.signature.parameters[1].local;
        if(mode==0){auto array=b.node(hir::ExprKind::array_new,reals);std::vector<Expr> arguments;arguments.push_back(b.read(value));array->arguments.push_back(b.builtin("$vector_length",std::move(arguments)));body.body.statements.push_back(b.assign(b.data(self),std::move(array)));}
        else{
            b.require_values(body,value);
            if(mode==1)body.body.statements.push_back(b.assign(b.data(self),b.copied(b.read(value))));
            else{
                auto array=b.node(hir::ExprKind::array_new,reals);array->arguments.push_back(b.length(b.read(value)));body.body.statements.push_back(b.assign(b.data(self),std::move(array)));const auto i=b.local(body,Type::integer);body.body.statements.push_back(b.assign(b.read(i),b.integer(0)));
                auto item=b.node(hir::ExprKind::index,Type::integer);item->left=b.read(value);item->right=b.read(i);auto converted=b.node(hir::ExprKind::convert,Type::real);converted->left=std::move(item);std::vector<hir::Stmt> statements;statements.push_back(b.assign(b.index(b.data(self),b.read(i)),std::move(converted)));statements.push_back(b.assign(b.read(i),b.binary("+",b.read(i),b.integer(1),Type::integer)));body.body.statements.push_back(b.loop(i,b.length(b.read(value)),std::move(statements)));
            }
        }
        result.constructors.push_back(b.add(std::move(body)));
    }
    auto accessor=[&](std::string name,Type type,std::vector<std::pair<Type,std::string>> parameters,auto expression){auto body=b.routine(name,type,std::move(parameters));body.body.statements.push_back(b.returned(expression(body)));return b.add(std::move(body));};
    const auto get_data=accessor("data",reals,{},[&](auto& body){return b.data(body.signature.parameters[0].local);});
    const auto get_length=accessor("length",Type::integer,{},[&](auto& body){return b.length(b.data(body.signature.parameters[0].local));});
    const auto get_item=accessor("item.get",Type::real,{{Type::integer,"i"}},[&](auto& body){return b.index(b.data(body.signature.parameters[0].local),b.read(body.signature.parameters[1].local));});
    auto setter=b.routine("item.set",Type::unit,{{Type::integer,"i"},{Type::real,"value"}});setter.body.statements.push_back(b.assign(b.index(b.data(setter.signature.parameters[0].local),b.read(setter.signature.parameters[1].local)),b.read(setter.signature.parameters[2].local)));const auto set_item=b.add(std::move(setter));
    result.properties.push_back({result.owner,"data",reals,get_data,{},{},MemberAccess::public_member,false,"Data"});result.properties.push_back({result.owner,"length",Type::integer,get_length,{},{},MemberAccess::public_member,false,"Length"});result.properties.push_back({result.owner,"item",Type::real,get_item,set_item,{Type::integer},MemberAccess::public_member,true,"Item"});
    result.properties[0].declaration_order=1;result.properties[1].declaration_order=2;result.properties[2].declaration_order=0;
    result.methods["toarray"]=accessor("toarray",reals,{},[&](auto& body){return b.copied(b.data(body.signature.parameters[0].local));});
    result.methods["clone"]=accessor("clone",result.owner,{},[&](auto& body){auto value=b.node(hir::ExprKind::class_construct,result.owner);value->local=result.constructors[1];value->arguments.push_back(b.data(body.signature.parameters[0].local));return value;});
    auto to_ints=b.routine("tointarray",integers,{});const auto int_self=to_ints.signature.parameters[0].local,int_array=b.local(to_ints,integers),int_index=b.local(to_ints,Type::integer);
    auto allocated=b.node(hir::ExprKind::array_new,integers);allocated->arguments.push_back(b.length(b.data(int_self)));
    to_ints.body.statements.push_back(b.assign(b.read(int_array),std::move(allocated)));to_ints.body.statements.push_back(b.assign(b.read(int_index),b.integer(0)));
    std::vector<hir::Stmt> int_steps;auto int_target=b.node(hir::ExprKind::index,Type::integer);int_target->left=b.read(int_array);int_target->right=b.read(int_index);
    std::vector<Expr> int_args;int_args.push_back(b.index(b.data(int_self),b.read(int_index)));int_args.push_back(b.read(int_index));
    int_steps.push_back(b.assign(std::move(int_target),b.builtin("$vector_integer_value",std::move(int_args))));int_steps.push_back(b.assign(b.read(int_index),b.binary("+",b.read(int_index),b.integer(1),Type::integer)));
    to_ints.body.statements.push_back(b.loop(int_index,b.length(b.data(int_self)),std::move(int_steps)));to_ints.body.statements.push_back(b.returned(b.read(int_array)));result.methods["tointarray"]=b.add(std::move(to_ints));
    auto slice=b.routine("slice",result.owner,{{Type::integer,"startIndex"},{Type::integer,"count"}});
    const auto slice_self=slice.signature.parameters[0].local,start=slice.signature.parameters[1].local,count=slice.signature.parameters[2].local,destination=b.local(slice,result.owner),position=b.local(slice,Type::integer);
    std::vector<Expr> range_args;range_args.push_back(b.read(start));range_args.push_back(b.read(count));range_args.push_back(b.length(b.data(slice_self)));slice.body.statements.push_back(b.call(b.builtin("$vector_slice_range",std::move(range_args))));
    auto created=b.node(hir::ExprKind::class_construct,result.owner);created->local=result.constructors[0];created->arguments.push_back(b.read(count));slice.body.statements.push_back(b.assign(b.read(destination),std::move(created)));slice.body.statements.push_back(b.assign(b.read(position),b.integer(0)));
    std::vector<hir::Stmt> slice_steps;slice_steps.push_back(b.assign(b.index(b.data(destination),b.read(position)),b.index(b.data(slice_self),b.binary("+",b.read(start),b.read(position),Type::integer))));slice_steps.push_back(b.assign(b.read(position),b.binary("+",b.read(position),b.integer(1),Type::integer)));
    slice.body.statements.push_back(b.loop(position,b.read(count),std::move(slice_steps)));slice.body.statements.push_back(b.returned(b.read(destination)));result.methods["slice"]=b.add(std::move(slice));
    auto head=b.routine("head",result.owner,{{Type::integer,"n"}});auto head_call=b.node(hir::ExprKind::user_call,result.owner);head_call->local=result.methods.at("slice");head_call->arguments.push_back(b.read(head.signature.parameters[0].local));head_call->arguments.push_back(b.integer(0));head_call->arguments.push_back(b.read(head.signature.parameters[1].local));head.body.statements.push_back(b.returned(std::move(head_call)));result.methods["head"]=b.add(std::move(head));
    auto apply=b.routine("apply",result.owner,{{callbacks.transform,"f"}});const auto apply_self=apply.signature.parameters[0].local,transform=apply.signature.parameters[1].local,applied=b.local(apply,result.owner),apply_index=b.local(apply,Type::integer);
    auto apply_result=b.node(hir::ExprKind::class_construct,result.owner);apply_result->local=result.constructors[0];apply_result->arguments.push_back(b.length(b.data(apply_self)));apply.body.statements.push_back(b.assign(b.read(applied),std::move(apply_result)));apply.body.statements.push_back(b.assign(b.read(apply_index),b.integer(0)));
    auto transformed=b.node(hir::ExprKind::value_call,Type::real);transformed->left=b.read(transform);transformed->arguments.push_back(b.index(b.data(apply_self),b.read(apply_index)));
    std::vector<hir::Stmt> apply_steps;apply_steps.push_back(b.assign(b.index(b.data(applied),b.read(apply_index)),std::move(transformed)));apply_steps.push_back(b.assign(b.read(apply_index),b.binary("+",b.read(apply_index),b.integer(1),Type::integer)));
    apply.body.statements.push_back(b.loop(apply_index,b.length(b.data(apply_self)),std::move(apply_steps)));apply.body.statements.push_back(b.returned(b.read(applied)));result.methods["apply"]=b.add(std::move(apply));
    auto subvector=b.routine("subvectorby",result.owner,{{integers,"indices"}});const auto sub_self=subvector.signature.parameters[0].local,indices=subvector.signature.parameters[1].local,selected=b.local(subvector,result.owner),sub_index=b.local(subvector,Type::integer);
    auto sub_result=b.node(hir::ExprKind::class_construct,result.owner);sub_result->local=result.constructors[0];sub_result->arguments.push_back(b.length(b.read(indices)));subvector.body.statements.push_back(b.assign(b.read(selected),std::move(sub_result)));subvector.body.statements.push_back(b.assign(b.read(sub_index),b.integer(0)));
    auto source_index=b.node(hir::ExprKind::index,Type::integer);source_index->left=b.read(indices);source_index->right=b.read(sub_index);
    std::vector<hir::Stmt> sub_steps;sub_steps.push_back(b.assign(b.index(b.data(selected),b.read(sub_index)),b.index(b.data(sub_self),std::move(source_index))));sub_steps.push_back(b.assign(b.read(sub_index),b.binary("+",b.read(sub_index),b.integer(1),Type::integer)));
    subvector.body.statements.push_back(b.loop(sub_index,b.length(b.read(indices)),std::move(sub_steps)));subvector.body.statements.push_back(b.returned(b.read(selected)));result.methods["subvectorby"]=b.add(std::move(subvector));
    for(unsigned indexed=0;indexed<2;++indexed){
        auto matching=b.routine(indexed ? "indices.indexed" : "indices",callbacks.indices,{{indexed ? callbacks.indexed_predicate : callbacks.predicate,"cond"}});
        auto query=b.node(hir::ExprKind::array_view,callbacks.indices);query->local=static_cast<unsigned>(ArrayViewMethod::matching_indices);query->left=b.data(matching.signature.parameters[0].local);query->right=b.read(matching.signature.parameters[1].local);
        matching.body.statements.push_back(b.returned(std::move(query)));const auto id=b.add(std::move(matching));if(indexed)result.additional_overloads["indices"].push_back(id);else result.methods["indices"]=id;
    }
    for(const auto name:{"sqrt","exp","ln","abs"}){
        auto function=b.routine(std::string("math.")+name,Type::real,{{Type::real,"value"}},false);
        std::vector<Expr> args;args.push_back(b.read(function.signature.parameters[0].local));function.body.statements.push_back(b.returned(b.builtin(name,std::move(args))));const auto callback=b.add(std::move(function));
        auto method=b.routine(name,result.owner,{});auto call=b.node(hir::ExprKind::user_call,result.owner);call->local=result.methods.at("apply");call->arguments.push_back(b.read(method.signature.parameters[0].local));
        auto value=b.node(hir::ExprKind::routine_value,callbacks.transform);value->local=callback;call->arguments.push_back(std::move(value));method.body.statements.push_back(b.returned(std::move(call)));result.methods[name]=b.add(std::move(method));
    }
    const auto call_real=[&](std::size_t id,std::vector<Expr> args){auto value=b.node(hir::ExprKind::user_call,Type::real);value->local=id;value->arguments=std::move(args);return value;};
    for(bool dot:{false,true}){
        auto routine=b.routine(dot ? "dot" : "sum",Type::real,dot ? std::vector<std::pair<Type,std::string>>{{result.owner,"b"}} : std::vector<std::pair<Type,std::string>>{});
        const auto self=routine.signature.parameters[0].local,total=b.local(routine,Type::real),i=b.local(routine,Type::integer);
        if(dot){std::vector<Expr> lengths;lengths.push_back(b.length(b.data(self)));lengths.push_back(b.length(b.data(routine.signature.parameters[1].local)));routine.body.statements.push_back(b.call(b.builtin("$ml_vector_lengths",std::move(lengths))));}
        routine.body.statements.push_back(b.assign(b.read(total),b.literal(Type::real,0.0)));routine.body.statements.push_back(b.assign(b.read(i),b.integer(0)));
        auto item=b.index(b.data(self),b.read(i));if(dot)item=b.binary("*",std::move(item),b.index(b.data(routine.signature.parameters[1].local),b.read(i)),Type::real);
        std::vector<hir::Stmt> steps;steps.push_back(b.assign(b.read(total),b.binary("+",b.read(total),std::move(item),Type::real)));steps.push_back(b.assign(b.read(i),b.binary("+",b.read(i),b.integer(1),Type::integer)));
        routine.body.statements.push_back(b.loop(i,b.length(b.data(self)),std::move(steps)));routine.body.statements.push_back(b.returned(b.read(total)));result.methods[dot ? "dot" : "sum"]=b.add(std::move(routine));
    }
    auto mean=b.routine("mean",Type::real,{});const auto mean_self=mean.signature.parameters[0].local;
    std::vector<Expr> nonempty;nonempty.push_back(b.length(b.data(mean_self)));mean.body.statements.push_back(b.call(b.builtin("$vector_nonempty",std::move(nonempty))));
    auto divisor=b.node(hir::ExprKind::convert,Type::real);divisor->left=b.length(b.data(mean_self));std::vector<Expr> sum_args;sum_args.push_back(b.read(mean_self));
    mean.body.statements.push_back(b.returned(b.binary("/",call_real(result.methods.at("sum"),std::move(sum_args)),std::move(divisor),Type::real)));result.methods["mean"]=b.add(std::move(mean));
    auto average=b.routine("average",Type::real,{});std::vector<Expr> average_args;average_args.push_back(b.read(average.signature.parameters[0].local));average.body.statements.push_back(b.returned(call_real(result.methods.at("mean"),std::move(average_args))));result.methods["average"]=b.add(std::move(average));
    auto norm2=b.routine("norm2",Type::real,{});std::vector<Expr> dot_args;dot_args.push_back(b.read(norm2.signature.parameters[0].local));dot_args.push_back(b.read(norm2.signature.parameters[0].local));norm2.body.statements.push_back(b.returned(call_real(result.methods.at("dot"),std::move(dot_args))));result.methods["norm2"]=b.add(std::move(norm2));
    auto norm=b.routine("norm",Type::real,{});std::vector<Expr> norm2_args;norm2_args.push_back(b.read(norm.signature.parameters[0].local));std::vector<Expr> sqrt_args;sqrt_args.push_back(call_real(result.methods.at("norm2"),std::move(norm2_args)));norm.body.statements.push_back(b.returned(b.builtin("sqrt",std::move(sqrt_args))));result.methods["norm"]=b.add(std::move(norm));
    for(bool maximum:{false,true}){
        auto routine=b.routine(maximum ? "max" : "min",Type::real,{});const auto self=routine.signature.parameters[0].local,best=b.local(routine,Type::real),i=b.local(routine,Type::integer);
        routine.body.statements.push_back(b.assign(b.read(best),b.index(b.data(self),b.integer(0))));routine.body.statements.push_back(b.assign(b.read(i),b.integer(1)));
        hir::Stmt replace;replace.kind=hir::StmtKind::conditional;replace.location=at;replace.expression=b.binary(maximum ? ">" : "<",b.index(b.data(self),b.read(i)),b.read(best),Type::boolean);replace.body=std::make_unique<hir::Stmt>(b.assign(b.read(best),b.index(b.data(self),b.read(i))));
        std::vector<hir::Stmt> steps;steps.push_back(std::move(replace));steps.push_back(b.assign(b.read(i),b.binary("+",b.read(i),b.integer(1),Type::integer)));routine.body.statements.push_back(b.loop(i,b.length(b.data(self)),std::move(steps)));routine.body.statements.push_back(b.returned(b.read(best)));result.methods[maximum ? "max" : "min"]=b.add(std::move(routine));
    }
    auto normalize=b.routine("normalize",result.owner,{});const auto normalize_self=normalize.signature.parameters[0].local,squares=b.local(normalize,Type::real),magnitude=b.local(normalize,Type::real),normalize_index=b.local(normalize,Type::integer);
    std::vector<Expr> squares_args;squares_args.push_back(b.read(normalize_self));normalize.body.statements.push_back(b.assign(b.read(squares),call_real(result.methods.at("norm2"),std::move(squares_args))));
    hir::Stmt positive;positive.kind=hir::StmtKind::conditional;positive.location=at;positive.expression=b.binary(">",b.read(squares),b.literal(Type::real,0.0),Type::boolean);positive.body=std::make_unique<hir::Stmt>();positive.body->location=at;
    std::vector<Expr> magnitude_args;magnitude_args.push_back(b.read(squares));positive.body->statements.push_back(b.assign(b.read(magnitude),b.builtin("sqrt",std::move(magnitude_args))));positive.body->statements.push_back(b.assign(b.read(normalize_index),b.integer(0)));
    std::vector<hir::Stmt> normalize_steps;normalize_steps.push_back(b.assign(b.index(b.data(normalize_self),b.read(normalize_index)),b.binary("/",b.index(b.data(normalize_self),b.read(normalize_index)),b.read(magnitude),Type::real)));normalize_steps.push_back(b.assign(b.read(normalize_index),b.binary("+",b.read(normalize_index),b.integer(1),Type::integer)));
    positive.body->statements.push_back(b.loop(normalize_index,b.length(b.data(normalize_self)),std::move(normalize_steps)));normalize.body.statements.push_back(std::move(positive));normalize.body.statements.push_back(b.returned(b.read(normalize_self)));result.methods["normalize"]=b.add(std::move(normalize));
    auto normalized=b.routine("normalized",result.owner,{});const auto copy=b.local(normalized,result.owner);auto cloned=b.node(hir::ExprKind::user_call,result.owner);cloned->local=result.methods.at("clone");cloned->arguments.push_back(b.read(normalized.signature.parameters[0].local));normalized.body.statements.push_back(b.assign(b.read(copy),std::move(cloned)));
    auto normalized_call=b.node(hir::ExprKind::user_call,result.owner);normalized_call->local=result.methods.at("normalize");normalized_call->arguments.push_back(b.read(copy));normalized.body.statements.push_back(b.call(std::move(normalized_call)));normalized.body.statements.push_back(b.returned(b.read(copy)));result.methods["normalized"]=b.add(std::move(normalized));
    // Closed operator helpers leave operand evaluation in the caller and run
    // element arithmetic in typed HIR under VM cancellation and budgets.
    for(unsigned mode=0;mode<10;++mode){
        const bool pair=mode<2 || mode==5 || mode==6,mutating=mode>=5 && mode<=7,scalar_first=mode==3 || mode==9;
        const std::string op=mode==0 || mode==8 || mode==9 ? "+" : mode==1 ? "-" : mode==4 ? "/" : mode==5 ? "+=" : mode==6 ? "-=" : mode==7 ? "*=" : "*";
        auto routine=b.routine("operator."+std::to_string(mode),result.owner,{{scalar_first ? Type::real : result.owner,"a"},{pair || scalar_first ? result.owner : Type::real,"b"}},false);
        const auto first=routine.signature.parameters[0].local,second=routine.signature.parameters[1].local,source=scalar_first ? second : first,scalar=scalar_first ? first : second;
        const auto destination=b.local(routine,result.owner),i=b.local(routine,Type::integer);
        if(mode==4){std::vector<Expr> args;args.push_back(b.read(scalar));routine.body.statements.push_back(b.call(b.builtin("$vector_divisor",std::move(args))));}
        if(pair){std::vector<Expr> lengths;lengths.push_back(b.length(b.data(first)));lengths.push_back(b.length(b.data(second)));routine.body.statements.push_back(b.call(b.builtin("$vector_operator_lengths",std::move(lengths))));}
        if(mutating)routine.body.statements.push_back(b.assign(b.read(destination),b.read(source)));
        else{auto value=b.node(hir::ExprKind::class_construct,result.owner);value->local=result.constructors[0];value->arguments.push_back(b.length(b.data(source)));routine.body.statements.push_back(b.assign(b.read(destination),std::move(value)));}
        std::optional<std::size_t> inverse;
        if(mode==4){inverse=b.local(routine,Type::real);routine.body.statements.push_back(b.assign(b.read(*inverse),b.binary("/",b.literal(Type::real,1.0),b.read(scalar),Type::real)));}
        routine.body.statements.push_back(b.assign(b.read(i),b.integer(0)));
        Expr value;
        if(pair)value=b.binary(mode==1 || mode==6 ? "-" : "+",b.index(b.data(first),b.read(i)),b.index(b.data(second),b.read(i)),Type::real);
        else if(mode==2 || mode==3)value=b.binary("*",b.read(scalar),b.index(b.data(source),b.read(i)),Type::real);
        else if(mode==4)value=b.binary("*",b.index(b.data(source),b.read(i)),b.read(*inverse),Type::real);
        else value=b.binary(mode==7 ? "*" : "+",b.index(b.data(source),b.read(i)),b.read(scalar),Type::real);
        std::vector<hir::Stmt> steps;steps.push_back(b.assign(b.index(b.data(destination),b.read(i)),std::move(value)));steps.push_back(b.assign(b.read(i),b.binary("+",b.read(i),b.integer(1),Type::integer)));
        routine.body.statements.push_back(b.loop(i,b.length(b.data(source)),std::move(steps)));routine.body.statements.push_back(b.returned(b.read(destination)));result.operators[op].push_back(b.add(std::move(routine)));
    }
    for(bool newline:{false,true}){
        auto output=b.routine(newline ? "println" : "print",Type::unit,{});auto sequence=b.node(hir::ExprKind::sequence_wrap,callbacks.values_sequence);sequence->left=b.data(output.signature.parameters[0].local);
        auto call=b.node(hir::ExprKind::print_call,callbacks.values_sequence);call->operation_type=callbacks.values_sequence;call->local=static_cast<unsigned>(newline ? PrintMethod::sequence_println : PrintMethod::sequence_print);call->arguments.push_back(std::move(sequence));call->arguments.push_back(b.read(module.print_delimiter.value()));
        output.body.statements.push_back(b.call(std::move(call)));result.methods[newline ? "println" : "print"]=b.add(std::move(output));
    }
    auto getter=b.routine("defaultformat.get",Type::string,{},false);getter.body.statements.push_back(b.initialize_call());getter.body.statements.push_back(b.returned(b.read(format)));getter.signature.name=std::string(vector_class_name)+".$static.defaultformat.get";const auto get_format=b.add(std::move(getter));module.static_methods.push_back({result.owner,"defaultformat.get",get_format,MemberAccess::private_member});
    auto format_setter=b.routine("defaultformat.set",Type::unit,{{Type::string,"value"}},false);format_setter.body.statements.push_back(b.initialize_call());format_setter.body.statements.push_back(b.assign(b.read(format),b.read(format_setter.signature.parameters[0].local)));format_setter.signature.name=std::string(vector_class_name)+".$static.defaultformat.set";const auto set_format=b.add(std::move(format_setter));module.static_methods.push_back({result.owner,"defaultformat.set",set_format,MemberAccess::private_member});result.static_properties.push_back({result.owner,"defaultstringformat",Type::string,get_format,set_format,{},MemberAccess::public_member,false,"DefaultStringFormat"});
    for(bool precision:{false,true}){
        auto tostring=b.routine(precision ? "tostring.precision" : "tostring",Type::string,precision ? std::vector<std::pair<Type,std::string>>{{Type::integer,"digits"}} : std::vector<std::pair<Type,std::string>>{});
        if(!precision){tostring.signature.name=std::string(vector_class_name)+".tostring";tostring.signature.object_to_string_override=true;tostring.signature.virtual_root=module.routines.size();}
        const auto self=tostring.signature.parameters[0].local,index=b.local(tostring,Type::integer),fmt=b.local(tostring,Type::string),buffer=b.local(tostring,builder);
        if(precision){
            tostring.body.statements.push_back(b.assign(b.read(buffer),b.resource(StringBuilderMethod::create_empty)));tostring.body.statements.push_back(b.append(buffer,b.text(u"G")));
            std::vector<Expr> digits;digits.push_back(b.read(tostring.signature.parameters[1].local));tostring.body.statements.push_back(b.append(buffer,b.builtin("inttostr",std::move(digits))));
            std::vector<Expr> text;text.push_back(b.read(buffer));tostring.body.statements.push_back(b.assign(b.read(fmt),b.resource(StringBuilderMethod::text,std::move(text))));
        }else{tostring.body.statements.push_back(b.initialize_call());tostring.body.statements.push_back(b.assign(b.read(fmt),b.read(format)));}
        tostring.body.statements.push_back(b.assign(b.read(buffer),b.resource(StringBuilderMethod::create_empty)));tostring.body.statements.push_back(b.append(buffer,b.text(u"[")));tostring.body.statements.push_back(b.assign(b.read(index),b.integer(0)));
        std::vector<hir::Stmt> statements;hir::Stmt separator;separator.kind=hir::StmtKind::conditional;separator.location=at;separator.expression=b.binary(">",b.read(index),b.integer(0),Type::boolean);separator.body=std::make_unique<hir::Stmt>(b.append(buffer,b.text(u",")));statements.push_back(std::move(separator));std::vector<Expr> arguments;arguments.push_back(b.index(b.data(self),b.read(index)));arguments.push_back(b.read(fmt));statements.push_back(b.append(buffer,b.builtin("$vector_format_value",std::move(arguments))));statements.push_back(b.assign(b.read(index),b.binary("+",b.read(index),b.integer(1),Type::integer)));tostring.body.statements.push_back(b.loop(index,b.length(b.data(self)),std::move(statements)));tostring.body.statements.push_back(b.append(buffer,b.text(u"]")));std::vector<Expr> final;final.push_back(b.read(buffer));tostring.body.statements.push_back(b.returned(b.resource(StringBuilderMethod::text,std::move(final))));const auto id=b.add(std::move(tostring));if(precision)result.additional_overloads["tostring"].push_back(id);else result.methods["tostring"]=id;
    }
    return result;
}
std::map<std::string,std::size_t> make_ml_vector_binding(hir::Module& module,Type owner,Type reals,Type integers,
    std::size_t integer_constructor,std::size_t clone,SourceLocation at){
    if(module.routines.size()+4>256 || module.locals.size()+20>4096)
        throw Error("E_LIMIT",at,"ML vector helper limit exceeded","Превышен лимит оболочек функций векторов ML");
    Builder b{module,at,owner,reals,Type::invalid,0,0};std::map<std::string,std::size_t> result;
    const auto nil_guard=[&](hir::RoutineBody& body,std::size_t slot,std::u16string name){
        hir::Stmt guard;guard.kind=hir::StmtKind::conditional;guard.location=at;
        guard.expression=b.binary("=",b.read(slot),b.node(hir::ExprKind::default_value,module.locals[slot].type),Type::boolean);
        std::vector<Expr> args;args.push_back(b.text(std::move(name)));
        guard.body=std::make_unique<hir::Stmt>(b.call(b.builtin("$ml_vector_nil",std::move(args))));
        body.body.statements.push_back(std::move(guard));
    };
    auto labels=b.routine("labels.toints",integers,{{owner,"y"}},false);
    const auto y=labels.signature.parameters[0].local,output=b.local(labels,integers),i=b.local(labels,Type::integer);
    nil_guard(labels,y,u"y");auto array=b.node(hir::ExprKind::array_new,integers);array->arguments.push_back(b.length(b.data(y)));
    labels.body.statements.push_back(b.assign(b.read(output),std::move(array)));
    labels.body.statements.push_back(b.assign(b.read(i),b.integer(0)));
    std::vector<hir::Stmt> statements;auto target=b.node(hir::ExprKind::index,Type::integer);target->left=b.read(output);target->right=b.read(i);
    std::vector<Expr> args;args.push_back(b.index(b.data(y),b.read(i)));
    statements.push_back(b.assign(std::move(target),b.builtin("$ml_label_integer",std::move(args))));
    statements.push_back(b.assign(b.read(i),b.binary("+",b.read(i),b.integer(1),Type::integer)));
    labels.body.statements.push_back(b.loop(i,b.length(b.data(y)),std::move(statements)));
    labels.body.statements.push_back(b.returned(b.read(output)));result["labelstoints"]=b.add(std::move(labels));
    auto from=b.routine("labels.fromints",owner,{{integers,"a"}},false);const auto a=from.signature.parameters[0].local;
    nil_guard(from,a,u"labels");auto constructed=b.node(hir::ExprKind::class_construct,owner);constructed->local=integer_constructor;constructed->arguments.push_back(b.read(a));
    from.body.statements.push_back(b.returned(std::move(constructed)));result["intstolabels"]=b.add(std::move(from));
    auto copied=b.routine("labels.cloneornil",owner,{{owner,"v"}},false);const auto v=copied.signature.parameters[0].local;
    hir::Stmt missing;missing.kind=hir::StmtKind::conditional;missing.location=at;missing.expression=b.binary("=",b.read(v),b.node(hir::ExprKind::default_value,owner),Type::boolean);
    missing.body=std::make_unique<hir::Stmt>(b.returned(b.node(hir::ExprKind::default_value,owner)));copied.body.statements.push_back(std::move(missing));
    auto call=b.node(hir::ExprKind::user_call,owner);call->local=clone;call->arguments.push_back(b.read(v));copied.body.statements.push_back(b.returned(std::move(call)));result["cloneornil"]=b.add(std::move(copied));
    auto check=b.routine("labels.checklength",Type::unit,{{owner,"a"},{owner,"b"}},false);
    std::vector<Expr> lengths;for(const auto& parameter:check.signature.parameters)lengths.push_back(b.length(b.data(parameter.local)));
    check.body.statements.push_back(b.call(b.builtin("$ml_vector_lengths",std::move(lengths))));result["checksamelength"]=b.add(std::move(check));return result;
}
}
