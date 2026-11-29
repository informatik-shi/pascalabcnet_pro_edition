#include "abc/core.hpp"
#include "../src/reflection.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code,std::size_t line=0){
    try{action();check(false,"Expected Object identity error");}
    catch(const abc::Error& e){check(e.code==code && !e.russian.empty() && (!line || e.location.line==line),"Wrong Object error, language or location");}
}
void run(std::string_view source){auto p=abc::compile(source);std::istringstream in;std::ostringstream out;abc::execute(p,in,out);}
}
int main(){
    for(const auto source:{"begin\nvar value:Object:=nil;\nWriteln(value.GetHashCode);end.",
        "begin\nvar value:Object:=nil;\nvar method:Object->boolean:=value.Equals;end.",
        "begin\nvar value:Object:=nil;\nvar method:()->integer:=value.GetHashCode;end."})
        error([&]{run(source);},"E_NIL",3);
    const auto delayed=abc::compile("function Missing:Object;begin Write('R');Result:=nil;end;function Argument:Object;begin Write('A');Result:=1;end;begin\nWriteln(Missing().Equals(Argument()));end.");
    std::istringstream in;std::ostringstream out;error([&]{abc::execute(delayed,in,out);},"E_NIL",2);
    check(out.str()=="RA","Object.Equals must evaluate receiver and argument before nil failure");
    for(const auto source:{"begin var value:Object:=1;var wrong:integer->boolean:=value.Equals;end.",
        "begin var value:Object:=1;var wrong:()->int64:=value.GetHashCode;end.",
        "begin var value:Object:=1;Writeln(value.Equals());end.",
        "begin var value:Object:=1;Writeln(value.GetHashCode(1));end."})
        error([&]{abc::compile(source);},"E_TYPE");
    const auto original=abc::compile("begin var value:Object:=1;var method:()->integer:=value.GetHashCode;Writeln(method());end.");
    auto guard=original;bool changed=false;
    for(auto& instruction:guard.code)if(instruction.op==abc::Op::require_method_target){instruction.operand=0;changed=true;break;}
    check(changed,"Missing virtual Object receiver check");error([&]{abc::verify(guard);},"E_BYTECODE");
    auto damaged=abc::compile("begin var value:Object:=1;Writeln(value.GetHashCode);end.");changed=false;
    for(auto& instruction:damaged.code)if(instruction.op==abc::Op::reflection_call && instruction.operand==static_cast<std::size_t>(abc::ReflectionMethod::object_hash)){
        instruction.operand=static_cast<std::size_t>(abc::ReflectionMethod::object_equals);changed=true;break;
    }
    check(changed,"Missing typed Object hash call");error([&]{abc::verify(damaged);},"E_BYTECODE");
    if(!failures)std::cout<<"Object Equals/GetHashCode signatures, delayed nil calls, saved targets and verification checked\n";
    return failures ? 1 : 0;
}
