#include "abc/core.hpp"
#include <iostream>
#include <sstream>

namespace {
int failures=0;
void check(bool condition,const char* message){if(!condition){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view expected,int line=0){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& caught){
        if(caught.code!=expected || caught.russian.empty()){
            check(false,"Wrong error or missing Russian diagnostic");
            std::cerr<<"Expected "<<expected<<", got "<<caught.code<<": "<<caught.what()<<'\n';
        }
        if(line)check(caught.location.line==line,"Object ToString failure must retain its source line");
    }
}
}
int main(){
    {
        auto program=abc::compile("var zero:integer;\ntype Broken=class public function ToString:string;override;\nbegin Writeln('render');\nResult:=(1 div zero).ToString;end;end;\nbegin Writeln('before');Writeln(Seq&<Broken>(new Broken).JoinToString);end.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_DIV_ZERO",4);
        check(output.str()=="before\nrender\n","Join must propagate ToString failures without printing its incomplete result");
    }
    {
        auto program=abc::compile("type Item=class public function ToString:string;override;end;"
            "var items:List<Item>;function Item.ToString:string;begin items.Add(Self);Result:='item';end;"
            "begin items:=new List<Item>;items.Add(new Item);Writeln(items.JoinToString('|'));end.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_MODIFIED");
    }
    {
        auto program=abc::compile("begin var missing:sequence of Object:=nil;Writeln(missing.JoinToString);end.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_NIL");
    }
    {
        auto program=abc::compile("begin Writeln(Seq&<Object>(1,nil,'text').JoinToString('|'));end.");bool forged=false;
        for(auto& instruction:program.code)if(instruction.op==abc::Op::sequence_join){instruction.operand=1;forged=true;}
        check(forged,"Missing typed object sequence join");
        error([&]{abc::verify(program);},"E_BYTECODE");
    }
    if(!failures)std::cout<<"Object join virtual ToString, callback exceptions, list versions, nil sources and bytecode checks passed\n";
    return failures ? 1 : 0;
}
