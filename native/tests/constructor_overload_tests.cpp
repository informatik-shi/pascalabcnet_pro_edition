#include "abc/core.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code){
    try{action();check(false,"Expected constructor overload error");}
    catch(const abc::Error& e){if(e.code!=code || e.russian.empty()){++failures;std::cerr<<"Expected "<<code<<", got "<<e.code<<": "<<e.what()<<'\n';}}
}
}
int main(){
    error([&]{abc::compile("type Item=class public constructor Create(value:integer);begin end;constructor Create(value:integer);begin end;end;begin end.");},"E_DUPLICATE");
    error([&]{abc::compile("type Item=class public constructor Create(value:integer);begin end;constructor Create(value:byte);begin end;end;begin var itemValue:=new Item('text');end.");},"E_TYPE");
    error([&]{abc::compile("type Base=class public constructor Create(first,second:integer);begin end;end;Derived=class(Base) public constructor Create(value:integer);begin inherited Create(value,0);end;end;begin var itemValue:=new Derived(1,2);end.");},"E_TYPE");
    error([&]{abc::compile("type Base=class public constructor Create(value:string);begin end;end;Derived=class(Base) public constructor Create(value:real);begin inherited Create('text');end;end;begin var itemValue:=new Derived('text');end.");},"E_TYPE");
    error([&]{abc::compile("type First=class end;Second=class end;Item=class public constructor Create(value:First);begin end;constructor Create(value:Second);begin end;end;begin var itemValue:=new Item(nil);end.");},"E_TYPE");
    error([&]{abc::compile("type Item=class public constructor Create(var value:integer);begin end;constructor Create(value:string);begin end;end;begin var itemValue:=new Item(1);end.");},"E_TYPE");
    error([&]{abc::compile("uses IniFile;type Item=class(TIniFile) public constructor Create(name:string;number:integer);begin inherited Create(name);end;end;begin Write('bad');var itemValue:=new Item('hidden.ini');end.");},"E_TYPE");
    error([&]{abc::compile("uses IniFile;type Base=class(TIniFile) public constructor Create(name:string;number:integer);begin inherited Create(name);end;end;Derived=class(Base) public constructor Create(name:string);begin inherited Create(name);end;end;begin end.");},"E_TYPE");
    error([&]{abc::compile("uses IniFile;begin var value:=new TIniFile;end.");},"E_TYPE");
    {
        auto p=abc::compile("type Item=class public number:integer;constructor Create(value:integer);begin number:=value;end;end;begin var itemValue:=new Item;Writeln(itemValue.number);end.");
        std::istringstream in;std::ostringstream out;abc::execute(p,in,out);
        check(out.str()=="0\n","Class default construction remains available without calling a required-argument Create");
    }
    if(!failures)std::cout<<"Constructor duplicate signatures, hidden base groups, ambiguity, var arguments and default construction verified\n";
    return failures ? 1 : 0;
}
