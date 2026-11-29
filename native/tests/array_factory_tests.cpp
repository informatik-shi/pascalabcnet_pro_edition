#include "abc/core.hpp"
#include <iostream>
#include <sstream>
#include <string_view>

namespace {
int failures=0;
std::string run(std::string_view source){
    auto program=abc::compile(source);std::istringstream input;std::ostringstream output;
    abc::execute(program,input,output);return output.str();
}
template<class F> void error(F action,std::string_view expected){
    try{action();++failures;std::cerr<<"Expected "<<expected<<'\n';}
    catch(const abc::Error& caught){
        if(caught.code!=expected || caught.russian.empty()){
            ++failures;std::cerr<<"Expected bilingual "<<expected<<", got "<<caught.code<<": "<<caught.what()<<'\n';
        }
    }
}
}
int main(){
    error([&]{(void)abc::compile("begin Write('bad');var matrix:=new integer[1,2];var values:=Arr(matrix);end.");},"E_TYPE");
    error([&]{(void)run("begin var a:array of integer:=nil;Writeln(Arr(a));end.");},"E_NIL");
    error([&]{(void)run("begin var a:sequence of integer:=nil;Writeln(Arr(a));end.");},"E_ARGUMENT");
    error([&]{(void)run("type A=array[1..2] of integer;begin Writeln(Arr(default(A)));end.");},"E_ARGUMENT");
    for(const auto source:{
        "begin var a:array of integer:=nil;Writeln(Arr&<integer>(a));end."})
        error([&]{(void)run(source);},"E_NIL");
    for(const auto source:{
        "begin var a:sequence of integer:=nil;Writeln(Arr&<integer>(a));end.",
        "begin var a:string:=nil;Writeln(Arr&<char>(a));end.",
        "begin var a:array of string:=nil;Writeln(Arr&<Object>(a));end.",
        "begin Writeln(Arr&<integer>(nil));end."})
        error([&]{(void)run(source);},"E_ARGUMENT");
    for(const auto source:{
        "begin Writeln(Arr&<integer,real>(1));end.",
        "begin Writeln(Arr&<integer>('wrong'));end.",
        "begin Writeln(Arr&<real>(new integer[1](1)));end."})
        error([&]{(void)abc::compile(source);},"E_TYPE");
    error([]{(void)abc::compile("begin Writeln(Arr&<Object>(new integer[1](1)));end.");},"E_UNSUPPORTED");
    try{
        const auto result=run("begin var emptyA:=Arr&<integer>();var emptyB:=Arr&<integer>();Writeln(emptyA=nil,'|',emptyA=emptyB,'|',emptyA.Length);end.");
        if(result!="False|False|0\n"){++failures;std::cerr<<"Empty Arr<T> identity/default mismatch: "<<result;}
    }catch(const abc::Error& caught){++failures;std::cerr<<caught.what()<<'\n';}
    {
        auto program=abc::compile("function Missing:sequence of integer;begin Writeln('argument');Result:=nil;end;begin Writeln(Arr&<integer>(Missing));end.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_ARGUMENT");
        if(output.str()!="argument\n"){++failures;std::cerr<<"Arr<T> must evaluate its source once before the nil error\n";}
    }
    {
        auto program=abc::compile("begin Writeln(Arr&<Object>(new string[1]('one')).Length);end.");
        bool changed=false;
        for(auto& routine:program.routines)if(routine.name=="$stdlib.array_element_upcast"){
            routine.parameters.front().type=abc::Type::integer;changed=true;
        }
        if(!changed){++failures;std::cerr<<"Missing typed array element conversion\n";}
        error([&]{abc::verify(program);},"E_BYTECODE");
    }
    if(!failures)std::cout<<"Explicit array factory type, nil and identity checks passed\n";
    return failures ? 1 : 0;
}
