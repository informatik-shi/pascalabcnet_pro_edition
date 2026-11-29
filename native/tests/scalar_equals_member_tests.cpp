#include "abc/core.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code,std::size_t line=0){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& failure){check(failure.code==code && !failure.russian.empty() && (!line || failure.location.line==line),"Wrong scalar Equals error or location");}
}
std::string run(std::string_view source){const auto p=abc::compile(source);std::istringstream in;std::ostringstream out;abc::execute(p,in,out);return out.str();}
}
int main(){
    error([]{run("begin\nvar missing:string:=nil;\nvar value:=missing.Equals(nil);end.");},"E_NIL",3);
    error([]{run("begin\nvar missing:string:=nil;\nvar method:string->boolean:=missing.Equals;end.");},"E_ARGUMENT",3);
    error([]{run("begin\nvar missing:string:=nil;\nvar method:Object->boolean:=missing.Equals;end.");},"E_ARGUMENT",3);
    for(const auto source:{"begin var value:=1;Writeln(value.Equals());end.",
        "begin var value:=1;var method:real->boolean:=value.Equals;end.",
        "begin var value:=BigInteger(1);var method:integer->boolean:=value.Equals;end.",
        "type E=(A,B);begin var value:=E.A;var method:E->boolean:=value.Equals;end."})
        error([&]{abc::compile(source);},"E_TYPE");
    check(run("var calls:integer;function Next:integer;begin calls+=1;Result:=1;end;begin Writeln(Next().Equals(1),'|',calls);end.")=="True|1\n",
        "Scalar Equals must evaluate its receiver once");
    check(run("begin var value:=1;var method:integer->boolean:=value.Equals;value:=2;Writeln(method(1),'|',method(2));end.")=="True|False\n",
        "Scalar Equals method must retain its captured receiver value");
    auto damaged=abc::compile("begin var value:=1;Writeln(value.Equals(1));end.");bool changed=false;
    for(auto& routine:damaged.routines)if(routine.name.starts_with("$stdlib.instance_equals_"))
        for(auto& instruction:routine.code)if(instruction.op==abc::Op::interface_call){instruction.operand=1;changed=true;break;}
    check(changed,"Missing closed scalar equality call");error([&]{abc::verify(damaged);},"E_BYTECODE");
    if(!failures)std::cout<<"Scalar Equals typed/Object overloads, captures, nil diagnostics and verified dispatch checked\n";
    return failures ? 1 : 0;
}
