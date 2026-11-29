#include "abc/core.hpp"
#include <iostream>
#include <sstream>

namespace {
int failures=0;
void check(bool condition,const char* message){if(!condition){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view expected){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& caught){check(caught.code==expected && !caught.russian.empty(),"Wrong code or missing Russian diagnostic");}
}
std::string run(std::string_view source){
    auto program=abc::compile(source);std::istringstream input;std::ostringstream output;
    abc::execute(program,input,output);return output.str();
}
}
int main(){
    for(const auto source:{
        "begin var n:=1;var show:integer->string:=n.ToString;end.",
        "begin var n:=1;var show:string->integer:=n.ToString;end.",
        "begin var b:=true;var show:string->string:=b.ToString;end.",
        "begin var b:=1bi;var bytes:()->array of integer:=b.ToByteArray;end.",
        "begin var n:=1;var show:(string,string)->string:=n.ToString;end.",
        "begin var n:=1;var compare:string->integer:=n.CompareTo;end.",
        "begin var n:=1;var compare:integer->string:=n.CompareTo;end.",
        "type Color=(Red,Green);begin var value:=Color.Red;var show:integer->string:=value.ToString;end."})
        error([&]{(void)abc::compile(source);},"E_TYPE");
    error([]{(void)run("begin var n:=1;var show:string->string:=n.ToString;Writeln(show('Q2'));end.");},"E_FORMAT");
    error([]{(void)run("begin var n:=1;var show:string->string:=n.ToString;Writeln(show('C2'));end.");},"E_UNSUPPORTED");
    error([]{(void)run("type Color=(Red,Green);begin var value:=Color.Red;var show:string->string:=value.ToString;Writeln(show('Q'));end.");},"E_FORMAT");
    {
        auto program=abc::compile("begin var text:string:=nil;Writeln('start');var show:()->string:=text.ToString;Writeln('bound');end.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_ARGUMENT");
        check(output.str()=="start\n","Nil String delegate must fail during binding");
    }
    {
        auto program=abc::compile("begin var text:='abc';var show:()->string:=text.ToString;Writeln(show());end.");
        bool forged=false;
        for(auto& instruction:program.code)if(instruction.op==abc::Op::require_method_target){instruction.type=abc::Type::big_integer;forged=true;break;}
        check(forged,"Missing String delegate target guard");
        error([&]{abc::verify(program);},"E_BYTECODE");
    }
    check(run("begin var n:=12;var show:()->string:=n.ToString;n:=99;Writeln(show());end.")=="12\n","Scalar delegate must capture the value");
    if(!failures)std::cout<<"Scalar method value signatures, snapshots, nil order and bytecode checks passed\n";
    return failures ? 1 : 0;
}
