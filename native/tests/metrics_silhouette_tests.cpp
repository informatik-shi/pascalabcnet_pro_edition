#include "abc/core.hpp"
#include <iostream>
#include <sstream>
#include <source_location>
namespace {
int failures=0;
void check(bool value,const char* message){if(!value){++failures;std::cerr<<message<<'\n';}}
std::string run(std::string_view source){auto program=abc::compile(source);std::istringstream input;std::ostringstream output;abc::execute(program,input,output);return output.str();}
template<class F> void error(F action,std::string_view code={},std::source_location at=std::source_location::current()){
    try{action();++failures;std::cerr<<"Missing Silhouette error at "<<at.line()<<'\n';}
    catch(const abc::Error& failure){if((!code.empty() && failure.code!=code) || failure.russian.empty()){++failures;std::cerr<<"Wrong Silhouette error at "<<at.line()<<": "<<failure.what()<<'\n';}}
}
}
int main(){
    const std::string prefix="uses MetricsABC,LinearAlgebraML;begin var empty:=new Matrix(0,1);var x:=new Matrix(3,1);x[0,0]:=real.NaN;x[1,0]:=real.PositiveInfinity;var bad:=new Matrix(3,2);bad[0,1]:=real.NaN;bad[1,0]:=real.PositiveInfinity;";
    struct Failure{const char* statement;const char* code;const char* english;const char* russian;};
    for(const auto& expected:std::initializer_list<Failure>{
        {"Metrics.SilhouetteSamples(nil,nil)","E_ARGUMENT","Argument X is null","Аргумент X равен nil"},
        {"Metrics.SilhouetteSamples(empty,nil)","E_ARGUMENT","Argument labels is null","Аргумент labels равен nil"},
        {"Metrics.SilhouetteSamples(empty,Arr(0))","E_ARGUMENT","Empty dataset for SilhouetteSamples","Пустой набор данных для SilhouetteSamples"},
        {"Metrics.SilhouetteScore(empty,Arr(0))","E_ARGUMENT","Empty dataset for SilhouetteSamples","Пустой набор данных для SilhouetteSamples"},
        {"Metrics.SilhouetteSamples(x,Arr(0))","E_ML_DIMENSION","Dimension mismatch: 1 and 3","Размерности не совпадают: 1 и 3"},
        {"Metrics.SilhouetteSamples(x,Arr(0,0,0))","E_ARGUMENT","Silhouette requires at least 2 clusters","Для вычисления Silhouette требуется минимум 2 кластера"},
        {"Metrics.SilhouetteSamples(x,Arr(0,1,2))","E_ARGUMENT","Invalid value in X at index 0","Некорректное значение в X на позиции 0"},
        {"x[0,0]:=0;Metrics.SilhouetteSamples(x,Arr(0,0,1))","E_ARGUMENT","Invalid value in X at index 1","Некорректное значение в X на позиции 1"},
        {"Metrics.SilhouetteSamples(bad,Arr(0,0,1))","E_ARGUMENT","Invalid value in X at index 1","Некорректное значение в X на позиции 1"}}){
        try{run(prefix+expected.statement+";end.");check(false,"Expected Silhouette validation failure");}
        catch(const abc::Error& failure){const bool matched=failure.code==expected.code && std::string(failure.what())==expected.english && failure.russian==expected.russian;check(matched,"Silhouette validation order and localized reasons must match source");if(!matched)std::cerr<<failure.what()<<" | "<<failure.russian<<'\n';}
    }
    for(const auto statement:{"Metrics.SilhouetteSamples()","Metrics.SilhouetteSamples(x)","Metrics.SilhouetteSamples(x,labels,3)","Metrics.SilhouetteScore&<integer>(x,labels)","Metrics.SilhouetteSamples(labels,labels)","Metrics.SilhouetteScore(x,Arr(0.0))","var saved:(Matrix,array of integer)->real:=Metrics.SilhouetteSamples","var saved:(Matrix,array of integer)->Vector:=Metrics.SilhouetteScore"})
        error([&]{(void)abc::compile("uses MetricsABC,LinearAlgebraML;begin var x:=new Matrix(2,1);var labels:=Arr(0,1);"+std::string(statement)+";end.");});
    error([]{(void)abc::compile("uses LinearAlgebraML;begin Metrics.SilhouetteSamples(new Matrix(2,1),Arr(0,1));end.");});
    error([]{(void)abc::compile("uses MetricsABC;begin var x:Matrix;end.");});
    for(const auto method:{"SilhouetteSamples","SilhouetteScore"}){
        auto evaluated=abc::compile("uses MetricsABC,LinearAlgebraML;function First:Matrix;begin Write('A');Result:=nil;end;function Second:array of integer;begin Write('B');Result:=nil;end;begin Metrics."+std::string(method)+"(First(),Second());end.");
        std::istringstream source;std::ostringstream destination;error([&]{abc::execute(evaluated,source,destination);},"E_ARGUMENT");check(destination.str()=="AB","Silhouette must evaluate both arguments before validation");
        try{run("uses MetricsABC,LinearAlgebraML;\nbegin\nvar saved:=Metrics."+std::string(method)+";\nsaved(new Matrix(0,1),Arr(0));\nend.");check(false,"Expected saved Silhouette failure");}
        catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==4 && std::string(failure.what())=="Empty dataset for SilhouetteSamples","Saved Silhouette calls must retain external sites and Samples diagnostics");}
        for(bool cancelled:{false,true}){
            auto program=abc::compile("uses MetricsABC,LinearAlgebraML;begin var x:=new Matrix(200,2);var labels:=new integer[200];labels[0]:=1;Write('R');Metrics."+std::string(method)+"(x,labels);end.");
            abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000000 : 1000;
            std::istringstream input;std::ostringstream output;std::size_t polls=0;if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
            error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","Silhouette typed loops must honor cancellation and instruction limits");
        }
    }
    {
        auto program=abc::compile("uses MetricsABC,LinearAlgebraML;begin var x:=new Matrix(100,2);var labels:=new integer[100];labels[0]:=1;Write('R');Metrics.SilhouetteSamples(x,labels);end.");
        abc::ExecutionOptions options;options.allocation_limit=500;std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str()=="R","Silhouette must account for its encoding, result and reusable cluster workspace");
    }
    if(!failures)std::cout<<"Silhouette validation order, saved sites and resources checked\n";
    return failures ? 1 : 0;
}
