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
