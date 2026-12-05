#include "abc/core.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool result,const char* message){if(!result){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code){
    try{action();check(false,"Expected public property rendering error");}
    catch(const abc::Error& caught){check(caught.code==code && !caught.russian.empty(),"Wrong property error or missing Russian diagnostic");}
}
}
int main(){
    for(const auto kind:{"class","record"})for(const auto call:{"Writeln(owner)","Writeln(Object(owner))","Writeln(ObjectToString(owner))"}){
        const auto looping=abc::compile("type C="+std::string(kind)+" public function ReadValue:integer;begin while True do begin end;end;property Value:integer read ReadValue;end;begin var owner:=new C;"+std::string(call)+";end.");
        abc::ExecutionOptions options;options.instruction_limit=2000;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(looping,input,output,options);},"E_LIMIT");
        check(output.str().empty(),"An interrupted property formatter must not emit partial class text");
        std::size_t polls=0;options.instruction_limit=1000000;options.cancelled=[&]{return ++polls>500;};
        error([&]{abc::execute(looping,input,output,options);},"E_CANCELLED");
        check(output.str().empty(),"A cancelled property formatter must not emit partial class text");
    }
    {
        const auto growing=abc::compile("type C=class public function ReadNext:C;begin Result:=new C;end;property Next:C read ReadNext;end;begin Writeln(new C);end.");
        abc::ExecutionOptions options;options.instruction_limit=1000000;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(growing,input,output,options);},"E_LIMIT");
        check(output.str().empty(),"Fresh recursive property objects must hit a native depth bound");
    }
    {
        const auto recursive=abc::compile("type R=record public function ReadNext:R;begin Result:=Self;end;property Next:R read ReadNext;end;begin var owner:R;Writeln(owner);end.");
        abc::ExecutionOptions options;options.instruction_limit=1000000;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(recursive,input,output,options);},"E_LIMIT");
        check(output.str().empty(),"Fresh recursive record copies must hit a native depth bound");
    }
    {
        const auto failing=abc::compile("type C=class public denominator:integer;function ReadValue:integer;begin Result:=1 div denominator;end;property Value:integer read ReadValue;end;begin Writeln(new C);end.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(failing,input,output);},"E_DIV_ZERO");
        check(output.str().empty(),"Getter errors propagate without partial class output");
    }
    {
        const auto unsupported=abc::compile("type P=^integer;C=class public function ReadValue:P;begin Result:=nil;end;property Value:P read ReadValue;end;begin Writeln(new C);end.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(unsupported,input,output);},"E_UNSUPPORTED");
    }
    if(!failures)std::cout<<"Public property callback budgets, cancellation, depth and diagnostic limits verified\n";
    return failures ? 1 : 0;
}
