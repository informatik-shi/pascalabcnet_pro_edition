#include "abc/core.hpp"
#include "../src/reflection.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code,std::size_t line=0){
    try{action();check(false,"Expected type classification error");}
    catch(const abc::Error& e){check(e.code==code && !e.russian.empty() && (!line || e.location.line==line),"Wrong classification error, language or location");}
}
void run(std::string_view source){auto p=abc::compile(source);std::istringstream in;std::ostringstream out;abc::execute(p,in,out);}
}
int main(){
    for(const auto declaration:{"var missing:string:=nil;","var missing:array of integer;",
        "var missing:System.Type:=nil;","var missing:Object;"})
        error([&]{run("begin\n"+std::string(declaration)+"\nvar saved:()->System.Type:=missing.GetType;end.");},"E_ARGUMENT",3);
    error([]{run("type C=class end;begin var missing:C;var saved:()->System.Type:=missing.GetType;end.");},"E_ARGUMENT");
    for(const auto source:{
        "begin var value:=1;var wrong:integer->System.Type:=value.GetType;end.",
        "begin var value:=1;var wrong:()->integer:=value.GetType;end.",
        "begin var value:=1;value.GetType(2);end.",
        "type P=^integer;begin var value:P;value.GetType;end.",
        "type P=^integer;begin var value:P;var saved:()->System.Type:=value.GetType;end."})
        error([&]{abc::compile(source);},"E_TYPE");
    const auto savedType=abc::compile("begin var values:=Arr(1);var saved:()->System.Type:=values.GetType;Writeln(saved().Name);end.");
    for(int mode=0;mode<3;++mode){auto damaged=savedType;bool changed=false;
        for(auto& instruction:damaged.code)if(instruction.op==abc::Op::require_method_target){
            check(instruction.operand==2,"GetType uses its nonvirtual target policy");
            if(mode==0)instruction.operand=3;
            else if(mode==1)instruction.type=abc::Type::integer;
            else instruction.operand=0;
            changed=true;break;
        }
        check(changed,"Missing saved GetType target check");error([&]{abc::verify(damaged);},"E_BYTECODE");
    }
    error([]{abc::compile("begin var missing:Collections.Stack<integer>;end.");},"E_UNSUPPORTED");
    error([]{abc::compile("uses Collections;begin var wrong:Collections.List<integer>;end.");},"E_TYPE");
    for(const auto member:{"IsValueType","IsClass","IsInterface","IsPrimitive","IsEnum"}){
        const std::string access=member;
        error([&]{run("begin\nvar missing:System.Type:=nil;\nWriteln(missing."+access+");end.");},"E_NIL",3);
        error([&]{abc::compile("begin Writeln(typeof(integer)."+access+"());end.");},"E_TYPE");
        error([&]{abc::compile("begin var t:=typeof(integer);t."+access+":=False;end.");},"E_TYPE");
    }
    const auto original=abc::compile("begin if typeof(integer).IsPrimitive then Writeln('ok');end.");
    for(int mode=0;mode<2;++mode){auto damaged=original;bool changed=false;
        for(auto& instruction:damaged.code)if(instruction.op==abc::Op::reflection_call){
            instruction.operand=static_cast<std::size_t>(mode ? abc::ReflectionMethod::count : abc::ReflectionMethod::type_element);changed=true;break;
        }
        check(changed,"Missing typed classification operation");error([&]{abc::verify(damaged);},"E_BYTECODE");
    }
    if(!failures)std::cout<<"Type classification nil errors, readonly properties and closed result metadata checked\n";
    return failures ? 1 : 0;
}
