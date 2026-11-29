#include "abc/core.hpp"
#include <iostream>
#include <sstream>

namespace {
int failures=0;
void check(bool condition,const char* message){if(!condition){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view expected){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& caught){
        if(caught.code!=expected || caught.russian.empty()){
            check(false,"Wrong error or missing Russian diagnostic");
            std::cerr<<"Expected "<<expected<<", got "<<caught.code<<": "<<caught.what()<<'\n';
        }
    }
}
}
int main(){
    for(const auto source:{
        "type L=List<integer>;R=List<real>;begin var value:Object:=new L;var wrong:=R(value);end.",
        "type A=(integer,string);B=(integer,integer);begin var pair:A:=(1,'text');var value:Object:=pair;var wrong:=B(value);end.",
        "type B=System.Text.StringBuilder;begin var value:Object:=1;var wrong:=B(value);end.",
        "type L=List<integer>;begin var value:Object:=nil;var missing:=L(value);missing.Add(1);end."}){
        auto program=abc::compile(source);std::istringstream input;std::ostringstream output;
        const auto expected=std::string_view(source).find("missing.Add")!=std::string_view::npos ? "E_NIL" : "E_CAST";
        error([&]{abc::execute(program,input,output);},expected);
    }
    {
        auto program=abc::compile("begin var forbidden:file of integer;var list:=new List<integer>;var value:Object:=list;end.");
        abc::Type file=abc::Type::invalid;
        for(std::size_t i=0;i<program.types.size();++i)if(program.types[i].kind==abc::CompoundKind::binary_file)file=static_cast<abc::Type>(64+i);
        bool forged=false;
        for(auto& instruction:program.code)if(instruction.op==abc::Op::object_cast && !(instruction.operand&1U)){
            instruction.operand=static_cast<std::size_t>(file)<<1U;forged=true;
        }
        check(file!=abc::Type::invalid && forged,"Missing Object payload metadata");
        error([&]{abc::verify(program);},"E_BYTECODE");
    }
    if(!failures)std::cout<<"Native Object closed casts, nil references and rejected file payload metadata passed\n";
    return failures ? 1 : 0;
}
