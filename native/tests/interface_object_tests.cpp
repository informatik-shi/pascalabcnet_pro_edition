#include "abc/core.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code){
    try{action();check(false,"Expected interface/Object conversion error");}
    catch(const abc::Error& e){if(e.code!=code || e.russian.empty()){++failures;std::cerr<<"Expected "<<code<<", got "<<e.code<<": "<<e.what()<<'\n';}}
}
void run(std::string_view source){auto p=abc::compile(source);std::istringstream in;std::ostringstream out;abc::execute(p,in,out);}
}
int main(){
    const std::string prefix="type IValue=interface function Add(value:integer):integer;end;";
    for(const auto body:{"begin var obj:Object:=1;IValue(obj);end.",
        "begin var obj:Object:='text';IValue(obj);end.",
        "type Plain=class end;begin var obj:Object:=new Plain;IValue(obj);end.",
        "type Plain=record number:integer;end;begin var value:Plain;var obj:Object:=value;IValue(obj);end."})
        error([&]{run(prefix+body);},"E_CAST");
    error([&]{run("begin var target:IComparable:=IComparable(Object(1));target.CompareTo(Object(int64(1)));end.");},"E_COMPARE");
    error([&]{abc::compile(prefix+"begin var obj:Object;var target:IValue:=obj;end.");},"E_TYPE");
    error([&]{abc::compile("begin IComparable();end.");},"E_TYPE");
    error([&]{abc::compile("procedure Use(var value:IComparable);begin end;begin Use(1);end.");},"E_TYPE");
    error([&]{abc::compile("type Child=interface(IComparable) end;procedure Pick(value:Object);begin end;procedure Pick(value:IComparable);begin end;begin var value:Child;Pick(value);end.");},"E_TYPE");
    auto p=abc::compile(prefix+"begin var target:IValue;var obj:Object:=target;var back:IValue:=IValue(obj);end.");
    auto invalid=p;bool box=false,cast=false;
    for(auto& instruction:invalid.code)if(instruction.op==abc::Op::object_cast){instruction.operand|=1U;box=true;}
    check(box,"Expected interface/Object boxing instruction");error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=p;for(auto& instruction:invalid.code)if(instruction.op==abc::Op::interface_cast){instruction.operand&=~std::size_t{1};cast=true;}
    check(cast,"Object/interface cast must carry a checked flag");error([&]{abc::verify(invalid);},"E_BYTECODE");
    if(!failures)std::cout<<"Interface/Object checked casts, incompatible payloads, implicit rejection and boxing metadata verified\n";
    return failures ? 1 : 0;
}
