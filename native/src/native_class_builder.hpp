#pragma once
#include "hir.hpp"
#include "stdlib.hpp"
#include "string_builder.hpp"
#include <algorithm>
namespace abc {
using NativeExpr=std::unique_ptr<hir::Expr>;
struct NativeClassBuilder {
    using Expr=NativeExpr;
    hir::Module& module;SourceLocation at;Type owner,data_type,builder;std::size_t format,state,initialize=0;std::string prefix="vector";
    Expr node(hir::ExprKind kind,Type type){auto value=std::make_unique<hir::Expr>();value->kind=kind;value->type=type;value->location=at;return value;}
    Expr read(std::size_t slot){auto value=node(hir::ExprKind::local,module.locals[slot].type);value->local=slot;return value;}
    Expr literal(Type type,Value data){auto value=node(hir::ExprKind::literal,type);value->value=std::move(data);return value;}
    Expr integer(std::int32_t n){return literal(Type::integer,n);}
    Expr text(std::u16string value){return literal(Type::string,std::move(value));}
    Expr data(std::size_t self){auto value=node(hir::ExprKind::field,data_type);value->left=read(self);value->local=0;return value;}
    Expr index(Expr array,Expr position){auto value=node(hir::ExprKind::index,Type::real);value->left=std::move(array);value->right=std::move(position);return value;}
    Expr length(Expr array){auto value=node(hir::ExprKind::length,Type::integer);value->left=std::move(array);value->local=1;return value;}
    Expr binary(std::string operation,Expr left,Expr right,Type type){auto value=node(hir::ExprKind::binary,type);value->operation=std::move(operation);value->left=std::move(left);value->right=std::move(right);return value;}
    Expr builtin(std::string_view name,std::vector<Expr> arguments={}){
        const auto catalog=stdlib::signatures();const auto found=std::find_if(catalog.begin(),catalog.end(),[&](const auto& entry){return entry.name==name && entry.parameters.size()==arguments.size() && std::equal(entry.parameters.begin(),entry.parameters.end(),arguments.begin(),[](Type parameter,const auto& argument){return parameter==argument->type;});});
        if(found==catalog.end())throw Error("E_HIR",at,"Missing native class helper","Отсутствует нативный помощник класса");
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
        hir::RoutineBody value;value.signature.name="$stdlib."+prefix+"."+name;value.signature.result=result;value.signature.owner=instance ? owner : Type::invalid;value.body.location=at;
        if(instance){const auto self=local(value,owner,"$self");value.signature.parameters.push_back({self,owner,false,false,false,"self"});}
        for(const auto& [type,label]:parameters){const auto slot=local(value,type,label);value.signature.parameters.push_back({slot,type,false,false,false,label});}
        if(result!=Type::unit)value.signature.result_local=local(value,result,"$result");return value;
    }
    std::size_t add(hir::RoutineBody value){const auto id=module.routines.size();module.routines.push_back(std::move(value));return id;}
    Expr copied(Expr input){auto value=node(hir::ExprKind::array_copy,data_type);value->left=std::move(input);return value;}
    void require_values(hir::RoutineBody& body,std::size_t values){
        hir::Stmt guard;guard.kind=hir::StmtKind::conditional;guard.location=at;guard.expression=binary("=",read(values),node(hir::ExprKind::default_value,module.locals[values].type),Type::boolean);guard.body=std::make_unique<hir::Stmt>(call(builtin("$vector_values_nil")));body.body.statements.push_back(std::move(guard));
    }
    hir::Stmt loop(std::size_t position,Expr limit,std::vector<hir::Stmt> statements){
        hir::Stmt result;result.kind=hir::StmtKind::loop;result.location=at;result.expression=binary("<",read(position),std::move(limit),Type::boolean);result.body=std::make_unique<hir::Stmt>();result.body->location=at;result.body->statements=std::move(statements);return result;
    }
};

}
