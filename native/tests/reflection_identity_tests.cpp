#include "abc/core.hpp"
#include "../src/reflection.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code,std::size_t line=0){
    try{action();check(false,"Expected metadata identity error");}
    catch(const abc::Error& e){check(e.code==code && !e.russian.empty() && (!line || e.location.line==line),"Wrong metadata identity error, language or location");}
}
void run(std::string_view source){auto p=abc::compile(source);std::istringstream in;std::ostringstream out;abc::execute(p,in,out);}
}
int main(){
    for(const auto source:{
        "uses System.Reflection;begin\nvar p:PropertyInfo:=nil;\nvar equalValue:Object->boolean:=p.Equals;end.",
        "uses System.Reflection;begin\nvar p:ParameterInfo:=nil;\nvar hashValue:()->integer:=p.GetHashCode;end.",
        "uses System.Reflection;begin\nvar p:MemberInfo:=nil;\nvar hashValue:()->integer:=p.GetHashCode;end.",
        "uses System.Reflection;begin\nvar p:ParameterInfo:=nil;\nWriteln(p.Equals(nil));end.",
        "uses System.Reflection;begin\nvar p:MemberInfo:=nil;\nWriteln(p.GetHashCode);end."})
        error([&]{run(source);},"E_NIL",3);
    const auto delayed=abc::compile("uses System.Reflection;function Missing:PropertyInfo;begin Write('R');Result:=nil;end;function Argument:Object;begin Write('A');Result:=1;end;begin\nWriteln(Missing().Equals(Argument()));end.");
    std::istringstream in;std::ostringstream out;error([&]{abc::execute(delayed,in,out);},"E_NIL",2);
    check(out.str()=="RA","Direct Equals must evaluate receiver and argument before nil failure");
    for(const auto source:{"uses System.Reflection;begin var p:PropertyInfo;var wrong:integer->boolean:=p.Equals;end.",
        "uses System.Reflection;begin var p:MemberInfo;var wrong:()->int64:=p.GetHashCode;end.",
        "uses System.Reflection;begin var p:PropertyInfo;Writeln(p.Equals());end.",
        "uses System.Reflection;begin var p:ParameterInfo;Writeln(p.GetHashCode(1));end."})
        error([&]{abc::compile(source);},"E_TYPE");
    auto damaged=abc::compile("type Probe=class public property Value:integer read 1;end;begin var p:=typeof(Probe).GetProperty('Value');Writeln(p.GetHashCode);end.");
    bool changed=false;for(auto& instruction:damaged.code)if(instruction.op==abc::Op::reflection_call && instruction.operand==static_cast<std::size_t>(abc::ReflectionMethod::metadata_hash)){
        instruction.operand=static_cast<std::size_t>(abc::ReflectionMethod::metadata_equals);changed=true;break;
    }
    check(changed,"Missing closed metadata hash call");error([&]{abc::verify(damaged);},"E_BYTECODE");
    if(!failures)std::cout<<"Metadata Equals/GetHashCode signatures, nil timing, argument order and verification checked\n";
    return failures ? 1 : 0;
}
