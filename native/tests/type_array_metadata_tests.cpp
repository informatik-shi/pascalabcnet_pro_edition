#include "abc/core.hpp"
#include "../src/reflection.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code,std::size_t line=0){
    try{action();check(false,"Expected Type metadata error");}
    catch(const abc::Error& e){check(e.code==code && !e.russian.empty() && (!line || e.location.line==line),"Wrong Type metadata error, language or location");}
}
void run(std::string_view source){auto p=abc::compile(source);std::istringstream in;std::ostringstream out;abc::execute(p,in,out);}
}
int main(){
    error([]{run("begin\nWriteln(typeof(integer).GetArrayRank());end.");},"E_ARGUMENT",2);
    error([]{run("type Fixed=array[1..2] of integer;begin\nWriteln(typeof(Fixed).GetArrayRank());end.");},"E_ARGUMENT",2);
    error([]{run("begin\nvar missing:System.Type:=nil;\nWriteln(missing.IsArray);end.");},"E_NIL",3);
    error([]{run("begin\nvar missing:System.Type:=nil;\nWriteln(missing.GetElementType);end.");},"E_NIL",3);
    error([]{run("begin\nvar missing:System.Type:=nil;\nvar rank:()->integer:=missing.GetArrayRank;end.");},"E_NIL",3);
    error([]{run("begin\nvar missing:System.Type:=nil;\nvar element:()->System.Type:=missing.GetElementType;end.");},"E_NIL",3);
    error([]{run("begin\nvar t:=typeof(integer);var rank:()->integer:=t.GetArrayRank;\nWriteln(rank());end.");},"E_ARGUMENT",3);
    for(const auto source:{"begin Writeln(typeof(integer).IsArray());end.",
        "begin Writeln(typeof(integer).GetArrayRank(1));end.",
        "begin var wrong:()->boolean:=typeof(integer).GetArrayRank;end.",
        "begin var wrong:()->integer:=typeof(integer).GetElementType;end."})
        error([&]{abc::compile(source);},"E_TYPE");
    const auto original=abc::compile("type A=array of integer;begin var t:=typeof(A);var rank:()->integer:=t.GetArrayRank;if t.IsArray then Writeln(rank());end.");
    for(int mode=0;mode<3;++mode){auto damaged=original;bool changed=false;
        for(auto& instruction:damaged.code){
            if(mode==0 && instruction.op==abc::Op::require_method_target){instruction.operand=0;changed=true;break;}
            if(mode && instruction.op==abc::Op::reflection_call){instruction.operand=static_cast<std::size_t>(mode==2 ? abc::ReflectionMethod::count : abc::ReflectionMethod::type_array_rank);changed=true;break;}
        }
        check(changed,"Missing Type descriptor guard or metadata operation");error([&]{abc::verify(damaged);},"E_BYTECODE");
    }
    if(!failures)std::cout<<"Type array/pointer metadata, saved methods, nil timing and verified result types checked\n";
    return failures ? 1 : 0;
}
