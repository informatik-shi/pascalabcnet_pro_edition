#include "abc/core.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code){
    try{action();check(false,"Expected named Tuple error");}
    catch(const abc::Error& e){check(e.code==code && !e.russian.empty(),"Wrong named Tuple error or missing Russian diagnostic");}
}
void run(std::string_view source){auto p=abc::compile(source);std::istringstream in;std::ostringstream out;abc::execute(p,in,out);}
}
int main(){
    for(const auto source:{
        "begin var value:=new Tuple<integer>();end.",
        "begin var value:=new Tuple<integer,integer>(1);end.",
        "begin var value:=new Tuple<integer>('text');end.",
        "begin var value:=new Tuple<integer>(1);value.Item1:=2;end.",
        "begin var value:=new Tuple<integer>(1);Writeln(value.ToString(1));end.",
        "begin Rec(1);end.",
        "type T=Tuple<integer>;begin var value:T:=(1,'text');end."})
        error([&]{abc::compile(source);},"E_TYPE");
    error([&]{abc::compile("type T=Tuple<integer,integer,integer,integer,integer,integer,integer,integer>;begin end.");},"E_UNSUPPORTED");
    for(const auto source:{
        "begin var value:Tuple<integer>;Writeln(value.Item1);end.",
        "begin var value:Tuple<integer>;var method:()->integer:=value.GetHashCode;end.",
        "begin var value:Tuple<integer>;var method:Object->boolean:=value.Equals;end.",
        "begin var value:Tuple<integer>;Writeln(value.ToString);end.",
        "begin var value:Tuple<integer>;var method:()->string:=value.ToString;end."})
        error([&]{run(source);},"E_NIL");
    auto valid=abc::compile("begin var value:=new Tuple<integer>(7);Writeln(value.Item1);end.");
    std::size_t tuple=valid.types.size();
    for(std::size_t n=0;n<valid.types.size();++n)
        if(valid.types[n].kind==abc::CompoundKind::tuple && valid.types[n].fields.size()==1){tuple=n;break;}
    check(tuple<valid.types.size(),"Single-element Tuple must have a closed verified type");
    if(tuple<valid.types.size()){
        auto invalid=valid;invalid.types[tuple].fields.clear();error([&]{abc::verify(invalid);},"E_BYTECODE");
        invalid=valid;invalid.types[tuple].fields[0].name="value";error([&]{abc::verify(invalid);},"E_BYTECODE");
        invalid=valid;invalid.types[tuple].fields[0].global=true;error([&]{abc::verify(invalid);},"E_BYTECODE");
    }
    if(!failures)std::cout<<"Named Tuple arities, constructor signatures, readonly fields, nil delegates and metadata verified\n";
    return failures ? 1 : 0;
}
