#include "abc/core.hpp"
#include <iostream>
#include <sstream>
#include <source_location>
namespace {
int failures=0;
void check(bool value,const char* message){if(!value){++failures;std::cerr<<message<<'\n';}}
std::string run(std::string_view source){auto program=abc::compile(source);std::istringstream input;std::ostringstream output;abc::execute(program,input,output);return output.str();}
template<class F> void error(F action,std::string_view code={},std::source_location at=std::source_location::current()){
    try{action();++failures;std::cerr<<"Missing report error at "<<at.line()<<'\n';}
    catch(const abc::Error& failure){if((!code.empty() && failure.code!=code) || failure.russian.empty()){++failures;std::cerr<<"Wrong report error at "<<at.line()<<": "<<failure.what()<<'\n';}}
}
}
int main(){
    struct Failure{const char* arguments;const char* code;const char* english;const char* russian;};
    for(const auto& expected:std::initializer_list<Failure>{
        {"nil,nil","E_ARGUMENT","Argument yTrue is null","Аргумент yTrue равен nil"},
        {"Arr(0),nil","E_ARGUMENT","Argument yPred is null","Аргумент yPred равен nil"},
        {"new integer[0],Arr(0)","E_ML_DIMENSION","Dimension mismatch: 0 and 1","Размерности не совпадают: 0 и 1"},
        {"new integer[0],new integer[0]","E_ARGUMENT","Empty dataset for ConfusionMatrix","Пустой набор данных для ConfusionMatrix"}}){
        try{run("uses MetricsABC;begin Metrics.ClassificationReport("+std::string(expected.arguments)+");end.");check(false,"Expected report validation failure");}
        catch(const abc::Error& failure){check(failure.code==expected.code && std::string(failure.what())==expected.english && failure.russian==expected.russian,"Report must preserve ConfusionMatrix validation and localized reasons");}
    }
    for(const auto statement:{"Metrics.ClassificationReport()","Metrics.ClassificationReport(one)","Metrics.ClassificationReport(one,two,3)","Metrics.ClassificationReport(Arr(0.0),two)","Metrics.ClassificationReport&<integer>(one,two)","var saved:(array of integer,array of integer)->real:=Metrics.ClassificationReport","var saved:integer->string:=Metrics.ClassificationReport","Metrics.ClassificationReport:=nil"})
        error([&]{(void)abc::compile("uses MetricsABC;begin var one:=Arr(0);var two:=Arr(0,1);"+std::string(statement)+";end.");});
    error([]{(void)abc::compile("begin Metrics.ClassificationReport(Arr(0),Arr(0));end.");});
    {
        auto program=abc::compile("uses MetricsABC;function First:array of integer;begin Write('A');Result:=nil;end;function Second:array of integer;begin Write('B');Result:=nil;end;begin Metrics.ClassificationReport(First(),Second());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");check(output.str()=="AB","Report arguments must evaluate before constructor validation");
    }
    try{run("uses MetricsABC;\nbegin\nvar saved:=Metrics.ClassificationReport;\nsaved(new integer[0],new integer[0]);\nend.");check(false,"Expected saved report validation failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==4 && std::string(failure.what())=="Empty dataset for ConfusionMatrix","Report construction must retain its external saved invocation site");}
    for(bool cancelled:{false,true}){
        auto program=abc::compile("uses MetricsABC;begin var a:=new integer[2000];var b:=new integer[2000];Write('R');Metrics.ClassificationReport(a,b);end.");
        abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000000 : 1000;
        std::istringstream input;std::ostringstream output;std::size_t polls=0;if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
        error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","Report typed loops must honor cancellation and instruction limits");
    }
    {
        auto program=abc::compile("uses MetricsABC;begin var a:=new integer[40];var b:=new integer[40];for var i:=0 to 39 do begin a[i]:=i;b[i]:=i;end;Write('R');Metrics.ClassificationReport(a,b);end.");
        abc::ExecutionOptions options;options.allocation_limit=250;std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str()=="R","Report must account for its confusion matrix before rendering");
    }
    if(!failures)std::cout<<"ClassificationReport validations, saved sites and resources checked\n";
    return failures ? 1 : 0;
}
