#include "abc/core.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void require(bool value,const char* message){if(!value){++failures;std::cerr<<message<<'\n';}}
void rejects(std::string_view source){
    try{abc::compile(source);require(false,"Expected compile-time type rejection");}
    catch(const abc::Error& failure){require(failure.code=="E_TYPE" && !failure.russian.empty(),"Expected a bilingual type error");}
}
std::string run(std::string_view source){auto p=abc::compile(source);std::istringstream input;std::ostringstream output;abc::execute(p,input,output);return output.str();}
}
int main(){
    rejects("type Item=class constructor(var value:byte);begin value:=1;end;end;begin var n:integer:=0;var current:=new Item(n);end.");
    rejects("function Pick(value:decimal):integer;overload;begin Result:=1;end;function Pick(value:string):integer;overload;begin Result:=2;end;begin var n:real:=1.5;Writeln(Pick(n));end.");
    rejects("uses System.Numerics;function Pick(value:Complex):integer;overload;begin Result:=1;end;function Pick(value:decimal):integer;overload;begin Result:=2;end;begin var n:integer:=7;Writeln(Pick(n));end.");
    rejects("uses System.Numerics;function Pick(value:BigInteger):integer;overload;begin Result:=1;end;function Pick(value:decimal):integer;overload;begin Result:=2;end;begin var n:integer:=7;Writeln(Pick(n));end.");
    require(run("var calls:integer;function InputValue:integer;begin calls+=1;Result:=-1;end;function Pick(value:byte):integer;overload;begin Result:=value;end;function Pick(value:int64):integer;overload;begin Result:=0;end;begin Writeln(Pick(InputValue),'|',calls);end.")=="255|1\n","Overload argument function must run once with source narrowing");
    require(run("function Pick(value:decimal):integer;overload;begin Result:=1;end;function Pick(value:object):integer;overload;begin Result:=2;end;begin var n:=7;Writeln(Pick(n));end.")=="1\n","Decimal must precede Object boxing");
    require(run("uses System.Numerics;function Pick(value:Complex):integer;overload;begin Result:=1;end;function Pick(value:object):integer;overload;begin Result:=2;end;begin var n:=7;Writeln(Pick(n));end.")=="1\n","Complex must precede Object boxing");
    if(!failures)std::cout<<"Routine overload conversions, ambiguity, exact var arguments and one-time evaluation checked\n";
    return failures ? 1 : 0;
}