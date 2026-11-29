#include "abc/core.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code,std::size_t line=0){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& failure){check(failure.code==code && !failure.russian.empty() && (!line || failure.location.line==line),"Wrong error, location or missing Russian diagnostic");}
}
std::string run(std::string_view source,abc::ExecutionOptions options={}){
    const auto program=abc::compile(source);std::istringstream in;std::ostringstream out;abc::execute(program,in,out,options);return out.str();
}
}
int main(){
    error([]{run("begin\nvar missing:string:=nil;\nvar value:=missing.GetHashCode();end.");},"E_NIL",3);
    error([]{run("begin\nvar missing:string:=nil;\nvar method:()->integer:=missing.GetHashCode;end.");},"E_ARGUMENT",3);
    for(const auto source:{"begin var value:=1;value.GetHashCode(2);end.",
        "begin var value:=1;var method:integer->integer:=value.GetHashCode;end."})
        error([&]{abc::compile(source);},"E_TYPE");
    check(run("var calls:integer;function Next:integer;begin calls+=1;Result:=7;end;begin Writeln(Next().GetHashCode(),'|',calls);end.")=="7|1\n",
        "Direct scalar hash must evaluate its receiver once");
    check(run("begin var value:=7;var method:()->integer:=value.GetHashCode;value:=9;Writeln(method(),'|',value.GetHashCode());end.")=="7|9\n",
        "Bound scalar hash must capture the original value");
    auto damaged=abc::compile("begin var value:=7;Writeln(value.GetHashCode());end.");bool changed=false;
    for(auto& routine:damaged.routines)if(routine.name.starts_with("$stdlib.instance_hash_"))
        for(auto& instruction:routine.code)if(instruction.op==abc::Op::interface_call){instruction.operand=99;changed=true;break;}
    check(changed,"Missing typed hash interface call");error([&]{abc::verify(damaged);},"E_BYTECODE");
    abc::ExecutionOptions options;options.instruction_limit=100;
    error([&]{run("begin var value:='"+std::string(4096,'x')+"';Writeln(value.GetHashCode());end.",options);},"E_LIMIT");
    if(!failures)std::cout<<"Public scalar hash values, receiver capture, nil diagnostics, bytecode and work limits checked\n";
    return failures ? 1 : 0;
}
