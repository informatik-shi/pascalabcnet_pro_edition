#include "abc/core.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code,std::size_t line=0){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& failure){check(failure.code==code && !failure.russian.empty() && (!line || failure.location.line==line),"Wrong Tuple.Equals error or location");}
}
std::string run(std::string_view source){const auto p=abc::compile(source);std::istringstream in;std::ostringstream out;abc::execute(p,in,out);return out.str();}
}
int main(){
    error([]{run("type Pair=(integer,string);begin\nvar absent:Pair:=nil;\nvar value:=absent.Equals(nil);end.");},"E_NIL",3);
    error([]{run("type Pair=(integer,string);begin\nvar absent:Pair:=nil;\nvar method:Object->boolean:=absent.Equals;end.");},"E_NIL",3);
    for(const auto source:{"begin var value:=(1,2);Writeln(value.Equals());end.",
        "type Pair=(integer,integer);begin var value:Pair:=(1,2);var method:Pair->boolean:=value.Equals;end."})
        error([&]{abc::compile(source);},"E_TYPE");
    error([]{abc::compile("begin var value:=(1,2,3,4,5,6,7,8);Writeln(value.Equals(nil));end.");},"E_UNSUPPORTED");
    check(run("type Pair=(integer,integer);var calls:integer;function Next:Pair;begin calls+=1;Result:=(1,2);end;begin Writeln(Next().Equals((1,2)),'|',calls);end.")=="True|1\n",
        "Tuple.Equals must evaluate its receiver once");
    const auto ordered=abc::compile("type Pair=(integer,integer);function Argument:Object;begin Writeln('argument');Result:=nil;end;begin var absent:Pair:=nil;Writeln(absent.Equals(Argument()));end.");
    std::istringstream in;std::ostringstream out;
    error([&]{abc::execute(ordered,in,out);},"E_NIL");
    check(out.str()=="argument\n","Direct Equals must evaluate its argument before checking the nil target");
    auto damaged=abc::compile("begin var value:=(1,2);Writeln(value.Equals((1,2)));end.");bool changed=false;
    for(auto& routine:damaged.routines)if(routine.name.starts_with("$stdlib.instance_equals_"))
        for(auto& instruction:routine.code)if(instruction.op==abc::Op::interface_call){instruction.operand=1;changed=true;break;}
    check(changed,"Missing typed equality dispatch");error([&]{abc::verify(damaged);},"E_BYTECODE");
    if(!failures)std::cout<<"Tuple Equals Object, exact signatures, nil timing and verified dispatch checked\n";
    return failures ? 1 : 0;
}
