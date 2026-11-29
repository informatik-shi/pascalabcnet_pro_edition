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
    for(const auto body:{"begin var target:IValue;Writeln(target.ToString);end.",
        "begin var target:IValue;var saved:()->string:=target.ToString;end."})
        error([&]{run(prefix+body);},"E_NIL");
    error([&]{abc::compile(prefix+"begin var target:IValue;target.ToString(1);end.");},"E_TYPE");
    error([&]{abc::compile(prefix+"begin var target:IValue;var wrong:integer->string:=target.ToString;end.");},"E_TYPE");
    for(const auto body:{"Writeln(target.GetType)","target.Equals(nil)","target.GetHashCode",
        "var saved:Object->boolean:=target.Equals",
        "var saved:()->integer:=target.GetHashCode"})
        error([&]{run(prefix+"begin var target:IValue;"+body+";end.");},"E_NIL");
    error([&]{run(prefix+"begin var target:IValue;var saved:()->System.Type:=target.GetType;end.");},"E_ARGUMENT");
    for(const auto body:{"target.GetType(1)","target.GetHashCode(1)","target.Equals()",
        "var wrong:integer->System.Type:=target.GetType","var wrong:()->string:=target.GetHashCode"})
        error([&]{abc::compile(prefix+"begin var target:IValue;"+body+";end.");},"E_TYPE");
    error([&]{abc::compile("type IValue=interface function GetType:string;end;begin var target:IValue;var wrong:()->System.Type:=target.GetType;end.");},"E_TYPE");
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
    {
        auto nilOutput=abc::compile(prefix+"begin var target:IValue;Writeln(target);end.");
        std::istringstream in;std::ostringstream out;abc::execute(nilOutput,in,out);
        check(out.str()=="nil\n","A nil user interface must render nil");
    }
    for(const auto call:{"Writeln(target)","Writeln(Arr&<IValue>(target))","Arr&<IValue>(target).Print"}){
        const auto looping=abc::compile(prefix+"type R=record(IValue)public function Add(value:integer):integer:=value;function ToString:string;override;begin while True do begin end;end;end;begin var item:R;var target:IValue:=item;"+call+";end.");
        abc::ExecutionOptions options;options.instruction_limit=2000;
        std::istringstream in;std::ostringstream out;
        error([&]{abc::execute(looping,in,out,options);},"E_LIMIT");
        std::size_t polls=0;options.instruction_limit=1000000;options.cancelled=[&]{return ++polls>2;};
        error([&]{abc::execute(looping,in,out,options);},"E_CANCELLED");
    }
    for(const auto source:{
        "type R=record data:^integer;end;begin var item:R;var boxed:Object:=item;Writeln(boxed);end.",
        "type IValue=interface function ReadValue:integer;end;R=record(IValue)public data:^integer;function ReadValue:integer:=0;end;begin var item:R;var target:IValue:=item;Writeln(target);end."})
        error([&]{run(source);},"E_UNSUPPORTED");
    for(const auto call:{"target.Equals(nil)","target.GetHashCode", "var saved:Object->boolean:=target.Equals;saved(nil)",
        "var saved:()->integer:=target.GetHashCode;saved()"}){
        const auto looping=abc::compile(prefix+"type R=record(IValue)public function Add(value:integer):integer:=value;function Equals(other:Object):boolean;override;begin while True do begin end;end;function GetHashCode:integer;override;begin while True do begin end;end;end;begin var item:R;var target:IValue:=item;"+call+";end.");
        abc::ExecutionOptions options;options.instruction_limit=2000;std::istringstream in;std::ostringstream out;
        error([&]{abc::execute(looping,in,out,options);},"E_LIMIT");
        std::size_t polls=0;options.instruction_limit=1000000;options.cancelled=[&]{return ++polls>2;};
        error([&]{abc::execute(looping,in,out,options);},"E_CANCELLED");
    }
    if(!failures)std::cout<<"Interface/Object casts, methods, Pascal output, limits and boxing metadata verified\n";
    return failures ? 1 : 0;
}
