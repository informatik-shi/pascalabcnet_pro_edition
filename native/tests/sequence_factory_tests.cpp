#include "abc/core.hpp"
#include <iostream>
#include <sstream>

namespace {
int failures=0;
void check(bool condition,const char* message){if(!condition){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view expected,int line=0){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& caught){
        if(caught.code!=expected || caught.russian.empty()){
            check(false,"Wrong error or missing Russian diagnostic");
            std::cerr<<"Expected "<<expected<<", got "<<caught.code<<": "<<caught.what()<<'\n';
        }
        if(line)check(caught.location.line==line,"Seq must report the current source call");
    }
}
}
int main(){
    for(const auto source:{"begin Writeln(Seq&<integer,real>(1));end.",
        "begin Writeln(Seq&<integer>(nil));end.",
        "begin Writeln(Seq&<Text>(nil));end.",
        "begin Writeln(Seq&<integer>('bad'));end.",
        "begin Writeln(Seq&<char>('abc'));end.",
        "begin Writeln(Seq&<integer>(Range(1,3)));end.",
        "type A=array[1..2] of integer;begin Writeln(Seq&<A>());end.",
        "type S=string[3];begin Writeln(Seq&<S>());end.",
        "begin Writeln(Seq&<file of integer>());end."})
        error([&]{(void)abc::compile(source);},"E_TYPE");
    {
        auto program=abc::compile("function Missing:array of integer;begin Writeln('argument');Result:=nil;end;\nbegin\nWriteln(Seq&<integer>(1).First);\nvar values:=Seq&<integer>(Missing);\nend.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_NIL",4);
        check(output.str()=="1\nargument\n","Seq must evaluate its nil array source once after earlier output");
    }
    {
        auto program=abc::compile("begin Writeln(Seq&<integer>(1,2).Count);end.");bool forged=false;
        for(auto& instruction:program.code)if(instruction.op==abc::Op::sequence_snapshot){instruction.operand=static_cast<std::size_t>(abc::Type::integer);forged=true;}
        check(forged,"Missing typed sequence snapshot");
        error([&]{abc::verify(program);},"E_BYTECODE");
    }
    if(!failures)std::cout<<"Explicit Seq element restrictions, params nil error, evaluation order and metadata checks passed\n";
    return failures ? 1 : 0;
}
