#include "abc/core.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
void rejects(std::string_view source){try{abc::compile(source);check(false,"Expected type rejection");}catch(const abc::Error& e){check(e.code=="E_TYPE" && !e.russian.empty(),"Expected bilingual repetition type error");}}
}
int main(){
    rejects("begin var f:integer->integer:=x->x;var repeated:=f*2;end.");
    rejects("procedure Action(value:integer);begin end;begin var p:integer->():=Action;var repeated:=p*2;end.");
    rejects("procedure Action;begin end;begin var p:procedure:=Action;var repeated:=p*1.5;end.");
    const auto missing=abc::compile("begin\nvar p:procedure:=nil;var repeated:=p*1;Write('created|');\nrepeated();end.");
    std::istringstream input;std::ostringstream output;
    try{abc::execute(missing,input,output);check(false,"Expected delayed nil callback failure");}
    catch(const abc::Error& e){check(e.code=="E_NIL" && !e.russian.empty() && e.location.line==3,"Nil repetition error must be bilingual at invocation");}
    check(output.str()=="created|","Nil repetition must be constructed before callback failure");
    const auto long_loop=abc::compile("procedure Action;begin end;begin var p:procedure:=Action;var repeated:=p*MaxInt;repeated();end.");
    for(int mode=0;mode<2;++mode){
        abc::ExecutionOptions options;int polls=0;if(mode==0)options.instruction_limit=300;else options.cancelled=[&]{return ++polls>30;};
        std::istringstream in;std::ostringstream out;
        try{abc::execute(long_loop,in,out,options);check(false,"Repetition ignored execution control");}
        catch(const abc::Error& e){check(e.code==(mode ? "E_CANCELLED" : "E_LIMIT") && !e.russian.empty(),"Wrong repetition execution-control error");}
    }
    if(!failures)std::cout<<"Procedure repetition type checks, delayed nil failure, instruction limit and cancellation checked\n";
    return failures ? 1 : 0;
}