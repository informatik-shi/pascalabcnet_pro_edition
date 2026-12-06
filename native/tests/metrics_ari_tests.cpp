#include "abc/core.hpp"
#include <iostream>
#include <sstream>
#include <source_location>
namespace {
int failures=0;
void check(bool value,const char* message){if(!value){++failures;std::cerr<<message<<'\n';}}
std::string run(std::string_view source){auto program=abc::compile(source);std::istringstream input;std::ostringstream output;abc::execute(program,input,output);return output.str();}
template<class F> void error(F action,std::string_view code={},std::source_location at=std::source_location::current()){
    try{action();++failures;std::cerr<<"Missing ARI error at "<<at.line()<<'\n';}
    catch(const abc::Error& failure){if((!code.empty() && failure.code!=code) || failure.russian.empty()){++failures;std::cerr<<"Wrong ARI error at "<<at.line()<<": "<<failure.what()<<'\n';}}
}
}
int main(){
    struct Failure{const char* arguments;const char* code;const char* english;const char* russian;};
    for(const auto& expected:std::initializer_list<Failure>{
        {"nil,nil","E_ARGUMENT","Argument yTrue is null","Аргумент yTrue равен nil"},
        {"new integer[0],nil","E_ARGUMENT","Argument yPred is null","Аргумент yPred равен nil"},
        {"new integer[0],Arr(0)","E_ML_DIMENSION","Dimension mismatch: 0 and 1","Размерности не совпадают: 0 и 1"}}){
        try{run("uses MetricsABC;begin Metrics.AdjustedRandIndex("+std::string(expected.arguments)+");end.");check(false,"Expected ARI validation failure");}
        catch(const abc::Error& failure){check(failure.code==expected.code && std::string(failure.what())==expected.english && failure.russian==expected.russian,"ARI must validate both arrays before its n < 2 shortcut");}
    }
    for(const auto statement:{"Metrics.AdjustedRandIndex()","Metrics.AdjustedRandIndex(one)","Metrics.AdjustedRandIndex(one,two,3)","Metrics.AdjustedRandIndex(Arr(0.0),two)","Metrics.AdjustedRandIndex&<integer>(one,two)","var saved:(array of integer,array of integer)->string:=Metrics.AdjustedRandIndex","var saved:integer->real:=Metrics.AdjustedRandIndex","Metrics.AdjustedRandIndex:=nil"})
        error([&]{(void)abc::compile("uses MetricsABC;begin var one:=Arr(0);var two:=Arr(0,1);"+std::string(statement)+";end.");});
    error([]{(void)abc::compile("begin Metrics.AdjustedRandIndex(Arr(0),Arr(0));end.");});
    error([]{(void)abc::compile("uses MetricsABC;begin var classes:array of integer;EncodeLabelsInt(Arr(0),classes);end.");});
    {
        auto program=abc::compile("uses MetricsABC;function First:array of integer;begin Write('A');Result:=nil;end;function Second:array of integer;begin Write('B');Result:=nil;end;begin Metrics.AdjustedRandIndex(First(),Second());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");check(output.str()=="AB","ARI arguments must evaluate before nil validation");
    }
    try{run("uses MetricsABC;\nbegin\nvar saved:=Metrics.AdjustedRandIndex;\nsaved(new integer[0],nil);\nend.");check(false,"Expected saved ARI failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==4 && std::string(failure.what())=="Argument yPred is null","ARI must retain its external saved invocation site");}
    for(bool cancelled:{false,true}){
        auto program=abc::compile("uses MetricsABC;begin var a:=new integer[2000];var b:=new integer[2000];Write('R');Metrics.AdjustedRandIndex(a,b);end.");
        abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000000 : 1000;
        std::istringstream input;std::ostringstream output;std::size_t polls=0;if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
        error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","ARI encoding and typed loops must honor cancellation and instruction limits");
    }
    {
        auto program=abc::compile("uses MetricsABC;begin var a:=new integer[40];var b:=new integer[40];for var i:=0 to 39 do begin a[i]:=i;b[i]:=i;end;Write('R');Metrics.AdjustedRandIndex(a,b);end.");
        abc::ExecutionOptions options;options.allocation_limit=500;std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str()=="R","ARI must account for its rectangular contingency matrix");
        auto small=abc::compile("uses MetricsABC;begin Writeln(Metrics.AdjustedRandIndex(new integer[0],new integer[0]),'|',Metrics.AdjustedRandIndex(Arr(7),Arr(-9)));end.");
        options.allocation_limit=64;std::istringstream source;std::ostringstream destination;
        try{abc::execute(small,source,destination,options);check(destination.str()=="1|1\n","Empty and single-element ARI inputs must return one without encoding");}
        catch(const abc::Error& failure){check(false,"ARI n < 2 must fit a small allocation budget");std::cerr<<failure.what()<<'\n';}
    }
    if(!failures)std::cout<<"AdjustedRandIndex validations, shortcuts and resources checked\n";
    return failures ? 1 : 0;
}
