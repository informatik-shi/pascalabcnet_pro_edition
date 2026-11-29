#include "abc/core.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code,std::size_t line=0){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& failure){check(failure.code==code && !failure.russian.empty() && (!line || failure.location.line==line),"Wrong tuple error, location or missing Russian diagnostic");}
}
std::string run(std::string_view source){const auto p=abc::compile(source);std::istringstream in;std::ostringstream out;abc::execute(p,in,out);return out.str();}
}
int main(){
    error([]{run("type Pair=(integer,integer);begin\nvar absent:Pair:=nil;\nvar value:=absent.GetHashCode();end.");},"E_NIL",3);
    error([]{run("type Pair=(integer,integer);begin\nvar absent:Pair:=nil;\nvar method:()->integer:=absent.GetHashCode;end.");},"E_NIL",3);
    error([]{abc::compile("begin var value:=(1,2);var method:integer->integer:=value.GetHashCode;end.");},"E_TYPE");
    error([]{abc::compile("begin var value:=(1,2,3,4,5,6,7,8);Writeln(value.GetHashCode());end.");},"E_UNSUPPORTED");
    check(run("type Pair=(integer,integer);var calls:integer;function Next:Pair;begin calls+=1;Result:=(1,2);end;begin Writeln(Next().GetHashCode(),'|',calls);end.")=="35|1\n",
        "Tuple hash must evaluate its receiver exactly once");
    auto damaged=abc::compile("begin var value:=(1,2);var method:()->integer:=value.GetHashCode;Writeln(method());end.");
    bool changed=false;
    for(auto& instruction:damaged.code)if(instruction.op==abc::Op::require_method_target){instruction.operand=0;changed=true;break;}
    check(changed,"Missing virtual tuple method target guard");error([&]{abc::verify(damaged);},"E_BYTECODE");
    damaged=abc::compile("begin var value:=(1,2);Writeln(value.GetHashCode());end.");changed=false;
    for(auto& routine:damaged.routines)for(auto& instruction:routine.code)
        if(instruction.op==abc::Op::require_method_target){instruction.type=abc::Type::integer;changed=true;break;}
    check(changed,"Missing direct tuple target guard");error([&]{abc::verify(damaged);},"E_BYTECODE");
    if(!failures)std::cout<<"Tuple instance hash values, capture, nil virtual targets and verified reference guards checked\n";
    return failures ? 1 : 0;
}
