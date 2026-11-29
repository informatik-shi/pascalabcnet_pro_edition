#include "abc/core.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code,std::size_t line=0){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& failure){check(failure.code==code && !failure.russian.empty() && (!line || failure.location.line==line),"Wrong CompareTo error or location");}
}
std::string run(std::string_view source){const auto p=abc::compile(source);std::istringstream in;std::ostringstream out;abc::execute(p,in,out);return out.str();}
}
int main(){
    error([]{run("begin var number:=1;var wrong:Object:=1.0;Writeln(number.CompareTo(wrong));end.");},"E_COMPARE");
    error([]{run("begin var text:string:='a';var compare:Object->integer:=text.CompareTo;Writeln(compare(#97));end.");},"E_COMPARE");
    error([]{run("begin\nvar missing:string:=nil;\nvar value:=missing.CompareTo(nil);end.");},"E_NIL",3);
    error([]{run("begin\nvar missing:string:=nil;\nvar method:Object->integer:=missing.CompareTo;end.");},"E_ARGUMENT",3);
    for(const auto source:{"begin var value:=1;var method:real->integer:=value.CompareTo;end.",
        "type E=(A,B);begin var value:=E.A;var method:E->integer:=value.CompareTo;end.",
        "begin var value:=1;var method:integer->boolean:=value.CompareTo;end."})
        error([&]{abc::compile(source);},"E_TYPE");
    check(run("begin var value:=1;Writeln(value.Equals(1),'|',value.CompareTo(1));end.")=="True|0\n",
        "Equality and comparison must not share helpers with incompatible results");
    check(run("var calls:integer;function Next:integer;begin calls+=1;Result:=1;end;begin Writeln(Next().CompareTo(1),'|',calls);end.")=="0|1\n",
        "CompareTo must evaluate its receiver once");
    auto damaged=abc::compile("begin var value:=1;Writeln(value.CompareTo(1));end.");bool changed=false;
    for(auto& routine:damaged.routines)if(routine.name.starts_with("$stdlib.instance_compareto_"))
        for(auto& instruction:routine.code)if(instruction.op==abc::Op::interface_call){instruction.operand=1;changed=true;break;}
    check(changed,"Missing closed comparison call");error([&]{abc::verify(damaged);},"E_BYTECODE");
    if(!failures)std::cout<<"CompareTo typed/Object overloads, nil diagnostics, helper isolation and verified dispatch checked\n";
    return failures ? 1 : 0;
}
