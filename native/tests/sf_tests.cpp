#include "abc/core.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool value,const char* message){if(!value){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view code={}){
    try{action();check(false,"Expected an SF diagnostic");}
    catch(const abc::Error& failure){check((code.empty() || failure.code==code) && !failure.russian.empty(),"Wrong or untranslated SF diagnostic");}
}
std::string run(std::string_view source,std::string_view input={}){
    auto program=abc::compile(source);std::istringstream in{std::string(input)};std::ostringstream out;
    abc::execute(program,in,out);return out.str();
}
}
int main(){
    for(const auto source:{
        "begin var v:SF.int;end.","begin Writeln(RI);end.",
        "uses SF;begin RI('prompt');end.","uses SF;begin RlnI(1);end.",
        "uses SF;begin Writeln(SF.bool(1));end.","uses SF;begin SF.int();end.",
        "uses SF;begin var f:SF.FunR:=SF.RI;end.",
        "uses SF;begin var f:integer->integer:=SF.RI;end.",
        "uses SF;begin var v:SF.Unknown;end.",
        "uses SF;begin var SF:=1;Writeln(SF.RI);end."})error([&]{abc::compile(source);});
    check(run("uses SF;type int=real;function RI:integer:=77;begin var n:int:=1.5;var exact:SF.int:=2;Writeln(n,'|',RI,'|',exact);end.")=="1.5|77|2\n","Imported SF names must allow user shadowing");
    check(run("uses SF;type FunI=real;begin var x:FunI:=2.5;var f:SF.FunI:=SF.RI;Writeln(x,'|',f());end.","9")=="2.5|9\n","Qualified SF aliases must bypass a local type alias");
    for(const auto name:{"RI","RI64","RBI","RR"}){
        error([&]{run("uses SF;begin Writeln("+std::string(name)+");end.","invalid");});
    }
    try{run("uses SF;begin\nvar f:SF.FunI:=SF.RI;\nWriteln(f());end.","bad");check(false,"Expected saved SF reader failure");}
    catch(const abc::Error& failure){check(failure.location.line==3 && !failure.russian.empty(),"Saved SF readers must report their external call site");}
    if(!failures)std::cout<<"SF import, shadowing, exact callable signatures and bilingual reader diagnostics checked\n";
    return failures ? 1 : 0;
}
