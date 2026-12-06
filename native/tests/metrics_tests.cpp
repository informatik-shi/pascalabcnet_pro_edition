#include "abc/core.hpp"
#include <iostream>
#include <sstream>
#include <source_location>
namespace {
int failures=0;
void check(bool value,const char* message){if(!value){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view code={},std::source_location location=std::source_location::current()){
    try{action();++failures;std::cerr<<"Missing Metrics diagnostic at "<<location.line()<<'\n';}
    catch(const abc::Error& failure){if((!code.empty() && failure.code!=code) || failure.russian.empty()){++failures;std::cerr<<"Wrong Metrics diagnostic at "<<location.line()<<": "<<failure.code<<' '<<failure.what()<<'\n';}}
}
std::string run(std::string_view source){auto program=abc::compile(source);std::istringstream input;std::ostringstream output;abc::execute(program,input,output);return output.str();}
}
int main(){
    const std::string prefix="uses MetricsABC,LinearAlgebraML;begin var empty:=new Vector(0);var one:=new Vector(1);var two:=new Vector(2);var nan:=new Vector(Arr(0.0,real.NaN));var badPred:=new Vector(Arr(real.PositiveInfinity,0.0));";
    struct Failure {const char* call;const char* code;const char* english;const char* russian;};
    for(const auto& expected:std::initializer_list<Failure>{
        {"Metrics.MSE(nil,nil)","E_ARGUMENT","Argument yTrue is null","Аргумент yTrue равен nil"},
        {"Metrics.MSE(one,nil)","E_ARGUMENT","Argument yPred is null","Аргумент yPred равен nil"},
        {"Metrics.MSE(empty,one)","E_ML_DIMENSION","Dimension mismatch: 0 and 1","Размерности не совпадают: 0 и 1"},
        {"Metrics.MSE(empty,empty)","E_ARGUMENT","Empty dataset for MSE","Пустой набор данных для MSE"},
        {"Metrics.RMSE(empty,empty)","E_ARGUMENT","Empty dataset for MSE","Пустой набор данных для MSE"},
        {"Metrics.MAE(empty,empty)","E_ARGUMENT","Empty dataset for MAE","Пустой набор данных для MAE"},
        {"Metrics.MSE(nan,badPred)","E_ARGUMENT","Invalid value in yPred at index 0","Некорректное значение yPred на позиции 0"},
        {"Metrics.MSE(nan,two)","E_ARGUMENT","Invalid value in yTrue at index 1","Некорректное значение yTrue на позиции 1"},
        {"Metrics.RMSE(two,nan)","E_ARGUMENT","Invalid value in yPred at index 1","Некорректное значение yPred на позиции 1"},
        {"Metrics.MAE(nan,two)","E_ARGUMENT","Invalid value in yTrue at index 1","Некорректное значение yTrue на позиции 1"},
        {"Metrics.MAE(two,nan)","E_ARGUMENT","Invalid value in yPred at index 1","Некорректное значение yPred на позиции 1"}}){
        try{run(prefix+expected.call+";end.");check(false,"Expected a Metrics regression failure");}
        catch(const abc::Error& failure){check(failure.code==expected.code && std::string(failure.what())==expected.english && failure.russian==expected.russian,"Metrics regression validation order and localized messages must match the source profile");}
    }
    for(const auto method:{"MSE","RMSE","MAE"}){
        error([&]{run(prefix+"Metrics."+method+"(nil,nil);end.");},"E_ARGUMENT");
        error([&]{run(prefix+"Metrics."+method+"(one,nil);end.");},"E_ARGUMENT");
    }
    for(const auto statement:{"Metrics.MSE()","Metrics.MSE(one)","Metrics.MSE(one,two,3)","Metrics.MSE('bad',two)","Metrics.MSE&<integer>(one,two)","var saved:Vector->real:=Metrics.MSE","var saved:(Vector,Vector)->integer:=Metrics.MSE"})
        error([&]{(void)abc::compile(prefix+statement+";end.");},"E_TYPE");
    error([&]{(void)abc::compile(prefix+"Metrics.MAE:=nil;end.");});
    error([]{(void)abc::compile("uses LinearAlgebraML;begin Metrics.MSE(Arr(1.0),Arr(1.0));end.");},"E_NAME");
    error([&]{(void)abc::compile(prefix+"Metrics.R2(one,one);end.");},"E_UNSUPPORTED");
    {
        const auto program=abc::compile("uses MetricsABC,LinearAlgebraML;function First:Vector;begin Write('A');Result:=nil;end;function Second:Vector;begin Write('B');Result:=nil;end;begin Metrics.RMSE(First(),Second());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");check(output.str()=="AB","Metrics must evaluate both arguments before validating nil");
    }
    try{run("uses MetricsABC,LinearAlgebraML;\nbegin\nvar saved:(Vector,Vector)->real:=Metrics.RMSE;\nsaved(new Vector(0),new Vector(0));\nend.");check(false,"Expected saved RMSE validation failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==4 && std::string(failure.what())=="Empty dataset for MSE","Saved RMSE must retain its external invocation source site and source MSE diagnostic");}
    for(const auto method:{"MSE","RMSE","MAE"}){
        const auto program=abc::compile("uses MetricsABC,LinearAlgebraML;begin var a:=new Vector(2000);var b:=new Vector(2000);Write('R');Metrics."+std::string(method)+"(a,b);end.");
        for(bool cancelled:{false,true}){
            abc::ExecutionOptions options;options.instruction_limit=cancelled ? 1000000 : 1000;
            std::istringstream input;std::ostringstream output;std::size_t polls=0;
            if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
            error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","Metrics typed loops must honor instruction limits and cancellation");
        }
    }
    {
        const auto program=abc::compile("uses MetricsABC,LinearAlgebraML;begin var a:=new Vector(20);var b:=new Vector(20);Writeln(Metrics.MSE(a,b));end.");
        abc::ExecutionOptions options;options.allocation_limit=64;std::istringstream input;std::ostringstream output;
        try{abc::execute(program,input,output,options);check(output.str()=="0\n","MSE must read its two vectors without allocating a result vector");}
        catch(const abc::Error& failure){check(false,"MSE should fit the bounded input-only allocation budget");std::cerr<<failure.what()<<'\n';}
    }
    if(!failures)std::cout<<"Metrics static calls, validations, call sites and resources checked\n";
    return failures ? 1 : 0;
}
