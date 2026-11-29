#include "abc/core.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code,int line=0){
    try{action();check(false,"Expected interface method value error");}
    catch(const abc::Error& e){
        if(e.code!=code || e.russian.empty()){++failures;std::cerr<<"Expected "<<code<<", got "<<e.code<<": "<<e.what()<<'\n';}
        if(line)check(e.location.line==line,"Interface method error must report its binding site");
    }
}
void run(const abc::Program& p,const abc::ExecutionOptions& options={}){
    std::istringstream in;std::ostringstream out;abc::execute(p,in,out,options);
}
}
int main(){
    for(const auto source:{
        "begin var target:IComparable<integer>;var method:real->integer:=target.CompareTo;end.",
        "begin var target:IEquatable<integer>;var method:integer->integer:=target.Equals;end.",
        "begin var target:ISet<integer>;var method:integer->():=target.Add;end.",
        "begin var target:IList<integer>;var method:real->integer:=target.IndexOf;end.",
        "begin var target:IDictionary<integer,string>;var method:(integer,string)->boolean:=target.TryGetValue;end.",
        "begin var target:IList<integer>;var method:()->IEnumerator<integer>:=target.GetEnumerator;end.",
        "begin var target:ICollection<integer>;var method:()->integer:=target.Count;end.",
        "begin var target:sequence of integer;var method:()->integer:=target.GetEnumerator;end.",
        "begin var target:IEnumerator<integer>;var method:integer->boolean:=target.MoveNext;end.",
        "begin var target:IEnumerator<integer>;var method:()->boolean:=target.Dispose;end.",
        "begin var target:IEnumerator<integer>;var method:()->integer:=target.Current;end.",
        "type Probe=interface procedure Step(var value:integer);end;begin var target:Probe;var method:integer->():=target.Step;end."})
        error([&]{abc::compile(source);},"E_TYPE");
    for(const auto source:{
        "begin\nvar target:IComparable<integer>;\nvar method:integer->integer:=target.CompareTo;end.",
        "begin\nvar target:IEquatable<string>;\nvar method:string->boolean:=target.Equals;end.",
        "begin\nvar target:ICollection<integer>;\nvar method:integer->():=target.Add;end.",
        "begin\nvar target:IList<integer>;\nvar method:integer->integer:=target.IndexOf;end.",
        "begin\nvar target:ISet<integer>;\nvar method:integer->boolean:=target.Add;end.",
        "begin\nvar target:sequence of integer;\nvar method:()->IEnumerator<integer>:=target.GetEnumerator;end.",
        "begin\nvar target:IEnumerator<integer>;\nvar method:()->boolean:=target.MoveNext;end.",
        "begin\nvar target:IEnumerator<integer>;\nvar method:()->():=target.Dispose;end.",
        "type TryFind=function(key:integer;var value:string):boolean;begin\nvar target:IDictionary<integer,string>;\nvar method:TryFind:=target.TryGetValue;end.",
        "type Probe=interface function Add(value:integer):integer;end;begin\nvar target:Probe;\nvar method:integer->integer:=target.Add;end."}){
        auto p=abc::compile(source);error([&]{run(p);},"E_NIL",3);
    }
    auto p=abc::compile("type Mutate=procedure(var value:integer);Probe=interface procedure Step(var value:integer);end;begin var target:Probe;var method:Mutate:=target.Step;end.");
    bool guard=false,forward=false;
    auto invalid=p;for(auto& instruction:invalid.code)if(instruction.op==abc::Op::require_method_target){instruction.operand=0;guard=true;}
    check(guard,"Interface binding must have a verified virtual target guard");
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=p;for(auto& routine:invalid.routines)if(routine.name.starts_with("$stdlib.bound_interface_")){
        check(routine.parameters.size()==1 && routine.parameters[0].by_reference,"Forwarder must retain its var signature");
        routine.parameters[0].by_reference=false;forward=true;
    }
    check(forward,"Expected closed typed interface forwarder");error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=p;bool slot=false;for(auto& routine:invalid.routines)for(auto& instruction:routine.code)
        if(instruction.op==abc::Op::interface_call){instruction.operand=1000;slot=true;}
    check(slot,"Expected typed interface call in forwarder");error([&]{abc::verify(invalid);},"E_BYTECODE");
    auto loop=abc::compile("type Mutate=procedure(var value:integer);Probe=interface procedure Step(var value:integer);end;Impl=class(Probe) public procedure Step(var value:integer);begin while True do Inc(value);end;end;begin var target:Probe:=new Impl;var saved:Mutate:=target.Step;var value:=0;saved(value);end.");
    abc::ExecutionOptions options;options.instruction_limit=100;error([&]{run(loop,options);},"E_LIMIT");
    options={};int polls=0;options.cancelled=[&]{return ++polls==50;};error([&]{run(loop,options);},"E_CANCELLED");
    check(polls==50,"Saved var procedure must preserve cancellation");
    if(!failures)std::cout<<"Interface method signatures, nil binding, var forwarding, guarded slots, limits and cancellation verified\n";
    return failures ? 1 : 0;
}
