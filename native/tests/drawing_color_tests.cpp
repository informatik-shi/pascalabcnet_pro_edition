#include "abc/core.hpp"
#include <algorithm>
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool value,const char* message){if(!value){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view code){
    try{action();check(false,"Expected drawing color error");}
    catch(const abc::Error& failure){
        if(failure.code!=code || failure.russian.empty()){
            ++failures;std::cerr<<"Expected "<<code<<", received "<<failure.code<<": "<<failure.what()<<'\n';
        }
    }
}
}
int main(){
    for(const auto body:{"var c:=RGB(1,2,3);c.R:=5","RGB(1,2)",
        "var f:(integer,integer,integer)->Color:=RGB","var c:=RGB(1,2,3);c.ToArgb(1)"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphABC,GraphWPF;begin var c:=RGB(1,2,3);end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphABC,GraphWPF;begin var a:GraphABC.Color:=GraphWPF.RGB(1,2,3);end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphABC;begin Writeln('before');Line(1,2,3,4);end.");},"E_UNSUPPORTED");
    error([&]{(void)abc::compile("uses GraphWPF,GraphABC;begin var p:Point;end.");},"E_UNSUPPORTED");
    for(const auto body:{"clRed:=RGB(1,2,3)","clRed()","const saved=clRed;begin saved:=clBlue;end",
        "var c:integer:=GraphABC.clRed"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphABC;const saved=clMoneyGreen;begin end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphABC;begin clMoneyGreen();end.");},"E_TYPE");
    for(const auto body:{"c.GetHashCode(1)","var f:integer->integer:=c.GetHashCode"})
        error([&]{(void)abc::compile("uses GraphABC;begin var c:=clRed;"+std::string(body)+";end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphABC;begin var c:=clRed;c.GetHashCode&<integer>();end.");},"E_UNSUPPORTED");
    for(const auto body:{"c.Equals()","c.Equals(c,c)","var f:Color->boolean:=c.Equals","Color.Equals(c)",
        "var f:(Color,Color)->boolean:=Color.Equals"})
        error([&]{(void)abc::compile("uses GraphABC;begin var c:=clRed;"+std::string(body)+";end.");},"E_TYPE");
    for(const auto body:{"Color.Red:=clBlue","Color.Red()","Color.Empty:=clRed","var f:()->Color:=Color.Red"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    for(const auto name:{"clAliceBlue","clAntiqueWhite","clAqua"})
        error([&]{(void)abc::compile("uses GraphABC;begin var c:="+std::string(name)+";end.");},"E_NAME");
    error([&]{(void)abc::compile("uses GraphABC,GraphWPF;begin var c:=Color.Red;end.");},"E_NAME");
    const auto hashing=abc::compile("uses GraphABC;begin for var i:=1 to 100 do Writeln(clRed.GetHashCode);end.");
    abc::ExecutionOptions hash_limit;hash_limit.instruction_limit=64;
    error([&]{std::istringstream input;std::ostringstream output;abc::execute(hashing,input,output,hash_limit);},"E_LIMIT");
    const auto reused=abc::compile("uses GraphABC;function ReadColor:Color;begin Result:=clMoneyGreen;end;"
        "begin Writeln(ReadColor);clMoneyGreen:=clRed;Writeln(ReadColor);end.");
    for(unsigned n=0;n<2;++n){std::istringstream input;std::ostringstream output;
        check(abc::execute(reused,input,output)==0 && output.str()=="Color [A=255, R=192, G=220, B=192]\nColor [Red]\n",
            "GraphABC mutable color must be shared across calls and reset between executions");}
    const auto typed=abc::compile("uses GraphABC;begin var c:=RGB(1,2,3);var channel:=c.R;var extracted:=GetRed(c);Writeln(channel,'|',extracted);end.");
    const auto channel=std::find_if(typed.locals.begin(),typed.locals.end(),[](const auto& value){return value.name=="channel";});
    const auto extracted=std::find_if(typed.locals.begin(),typed.locals.end(),[](const auto& value){return value.name=="extracted";});
    check(channel!=typed.locals.end() && channel->type==abc::Type::byte,"Color.R must have a known Byte type");
    check(extracted!=typed.locals.end() && extracted->type==abc::Type::integer,"GetRed must have a known Integer type");
    std::istringstream input;std::ostringstream output;check(abc::execute(typed,input,output)==0 && output.str()=="1|1\n","Typed color getters differ");
    abc::ExecutionOptions limited;limited.output_limit=1;error([&]{std::ostringstream sink;abc::execute(typed,input,sink,limited);},"E_LIMIT");
    abc::ExecutionOptions cancelled;cancelled.cancelled=[] {return true;};error([&]{std::ostringstream sink;abc::execute(typed,input,sink,cancelled);},"E_CANCELLED");
    if(failures)return 1;std::cout<<"Drawing.Color types, signatures, unsupported APIs and budgets passed\n";return 0;
}
