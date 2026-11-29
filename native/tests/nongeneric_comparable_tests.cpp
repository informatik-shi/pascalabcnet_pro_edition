#include "abc/core.hpp"
#include "../src/nongeneric_comparable.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code){
    try{action();check(false,"Expected nongeneric IComparable error");}
    catch(const abc::Error& e){if(e.code!=code || e.russian.empty()){++failures;std::cerr<<"Expected "<<code<<", got "<<e.code<<": "<<e.what()<<'\n';}}
}
void run(std::string_view source,const abc::ExecutionOptions& options={}){
    auto p=abc::compile(source);std::istringstream in;std::ostringstream out;abc::execute(p,in,out,options);
}
}
int main(){
    for(const auto source:{
        "type Item=class(IComparable) public function CompareTo(other:integer):integer;begin Result:=0;end;end;begin end.",
        "type Item=class(IComparable) public function CompareTo(other:Object):boolean;begin Result:=True;end;end;begin end.",
        "type Item=class end;begin var target:IComparable:=new Item;end.",
        "begin var target:IComparable;var method:integer->integer:=target.CompareTo;end."})
        error([&]{abc::compile(source);},"E_TYPE");
    for(const auto source:{"begin var target:IComparable;target.CompareTo(nil);end.",
        "begin var target:IComparable;var method:Object->integer:=target.CompareTo;end."})
        error([&]{run(source);},"E_NIL");
    error([&]{run("uses System.Collections.Generic;type Item=class(IComparable) public function CompareTo(other:Object):integer;begin Result:=31;end;end;begin Comparer&<Object>.Default.Compare(1,new Item);end.");},"E_COMPARE");
    const std::string looping="uses System.Collections.Generic;type Item=class(IComparable) public function CompareTo(other:Object):integer;begin while True do begin end;Result:=0;end;end;begin Comparer&<Item>.Default.Compare(new Item,new Item);end.";
    abc::ExecutionOptions options;options.instruction_limit=100;
    error([&]{run(looping,options);},"E_LIMIT");
    options={};int polls=0;options.cancelled=[&]{return ++polls==40;};
    error([&]{run(looping,options);},"E_CANCELLED");
    check(polls==40,"User CompareTo must observe cancellation");
    const std::string record_loop="uses System.Collections.Generic;type Item=record(IComparable) public function CompareTo(other:Object):integer;begin while True do begin end;Result:=0;end;end;begin var a,b:Item;Comparer&<Item>.Default.Compare(a,b);end.";
    options={};options.instruction_limit=100;
    error([&]{run(record_loop,options);},"E_LIMIT");
    options={};polls=0;options.cancelled=[&]{return ++polls==40;};
    error([&]{run(record_loop,options);},"E_CANCELLED");
    check(polls==40,"Record CompareTo must observe cancellation");
    auto valid=abc::compile("begin var target:IComparable;end.");
    std::size_t contract=valid.types.size();for(std::size_t n=0;n<valid.types.size();++n)
        if(abc::nongeneric_comparable_type(valid.types[n]))contract=n;
    check(contract<valid.types.size(),"Nongeneric IComparable must have one closed contract");
    if(contract<valid.types.size()){
        auto invalid=valid;invalid.types[contract].interfaces.edit().members[0].result=abc::Type::boolean;
        error([&]{abc::verify(invalid);},"E_BYTECODE");
        invalid=valid;invalid.types[contract].interfaces.edit().members[0].parameters[0].type=abc::Type::integer;
        error([&]{abc::verify(invalid);},"E_BYTECODE");
        invalid=valid;invalid.types[contract].interfaces.edit().members[0].default_indexer=true;
        error([&]{abc::verify(invalid);},"E_BYTECODE");
        invalid=valid;invalid.types[contract].interfaces.edit().members.clear();
        error([&]{abc::verify(invalid);},"E_BYTECODE");
        invalid=valid;invalid.types.push_back(valid.types[contract]);
        error([&]{abc::verify(invalid);},"E_BYTECODE");
    }
    if(!failures)std::cout<<"Nongeneric IComparable signatures, nil receivers, builtin priority, callback limits and reserved metadata verified\n";
    return failures ? 1 : 0;
}
