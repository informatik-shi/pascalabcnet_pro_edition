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
    error([&]{(void)abc::compile(prefix+"Metrics.SilhouetteScore(one,one);end.");},"E_UNSUPPORTED");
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
    for(const auto& expected:std::initializer_list<Failure>{
        {"Metrics.MAPE(nil,nil)","E_ARGUMENT","Argument yTrue is null","Аргумент yTrue равен nil"},
        {"Metrics.MAPE(one,nil)","E_ARGUMENT","Argument yPred is null","Аргумент yPred равен nil"},
        {"Metrics.MAPE(empty,one)","E_ML_DIMENSION","Dimension mismatch: 0 and 1","Размерности не совпадают: 0 и 1"},
        {"Metrics.MAPE(empty,empty)","E_ML","All target values are zero — MAPE is undefined","Все значения целевой переменной равны нулю — MAPE не определена"},
        {"Metrics.MAPE(two,two)","E_ML","All target values are zero — MAPE is undefined","Все значения целевой переменной равны нулю — MAPE не определена"},
        {"Metrics.MAPE(nan,badPred)","E_ARGUMENT","Argument yPred contains NaN or Infinity","Аргумент yPred содержит NaN или Infinity"},
        {"Metrics.MAPE(nan,two)","E_ARGUMENT","Argument yTrue contains NaN or Infinity","Аргумент yTrue содержит NaN или Infinity"},
        {"Metrics.R2(empty,empty)","E_ARGUMENT","Empty dataset for R2","Пустой набор данных для R2"},
        {"Metrics.R2(nan,badPred)","E_ARGUMENT","Invalid value in yTrue at index 1","Некорректное значение yTrue на позиции 1"},
        {"Metrics.R2(two,nan)","E_ARGUMENT","Invalid value in yPred at index 1","Некорректное значение yPred на позиции 1"}}){
        try{run(prefix+expected.call+";end.");check(false,"Expected a MAPE/R2 failure");}
        catch(const abc::Error& failure){check(failure.code==expected.code && std::string(failure.what())==expected.english && failure.russian==expected.russian,"MAPE and R2 must retain source-specific validation order and localized messages");}
    }
    for(const auto statement:{"Metrics.MAPE()","Metrics.MAPE(one)","Metrics.MAPE(one,two,3)","Metrics.MAPE&<integer>(one,two)","var saved:Vector->real:=Metrics.MAPE","var saved:(Vector,Vector)->integer:=Metrics.MAPE","Metrics.R2(one)","Metrics.R2&<integer>(one,two)"})
        error([&]{(void)abc::compile(prefix+statement+";end.");},"E_TYPE");
    {
        const auto program=abc::compile("uses MetricsABC,LinearAlgebraML;function First:Vector;begin Write('A');Result:=nil;end;function Second:Vector;begin Write('B');Result:=nil;end;begin Metrics.MAPE(First(),Second());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");check(output.str()=="AB","MAPE must evaluate both inputs before validation");
    }
    for(const auto method:{"MAPE","R2"}){
        try{run("uses MetricsABC,LinearAlgebraML;\nbegin\nvar saved:(Vector,Vector)->real:=Metrics."+std::string(method)+";\nsaved(new Vector(0),new Vector(0));\nend.");check(false,"Expected a saved MAPE/R2 failure");}
        catch(const abc::Error& failure){check(failure.location.line==4 && failure.code==(std::string_view(method)=="MAPE" ? "E_ML" : "E_ARGUMENT"),"Saved MAPE/R2 must retain the external invocation source site");}
        const auto program=abc::compile("uses MetricsABC,LinearAlgebraML;begin var a:=new Vector(2000);var b:=new Vector(2000);Write('R');Metrics."+std::string(method)+"(a,b);end.");
        for(bool cancelled:{false,true}){
            abc::ExecutionOptions options;options.instruction_limit=cancelled ? 1000000 : 1000;
            std::istringstream input;std::ostringstream output;std::size_t polls=0;
            if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
            error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","MAPE/R2 loops must honor instruction limits and cancellation");
        }
    }
    for(const auto& expected:std::initializer_list<Failure>{
        {"Metrics.MedianAE(nil,nil)","E_ARGUMENT","Argument yTrue is null","Аргумент yTrue равен nil"},
        {"Metrics.MedianAE(one,nil)","E_ARGUMENT","Argument yPred is null","Аргумент yPred равен nil"},
        {"Metrics.MedianAE(empty,one)","E_ML_DIMENSION","Dimension mismatch: 0 and 1","Размерности не совпадают: 0 и 1"},
        {"Metrics.MedianAE(empty,empty)","E_ARGUMENT","Empty dataset for MedianAbsoluteError","Пустой набор данных для MedianAbsoluteError"},
        {"Metrics.MedianAE(nan,badPred)","E_ARGUMENT","Invalid value in yPred at index 0","Некорректное значение yPred на позиции 0"},
        {"Metrics.MedianAE(nan,two)","E_ARGUMENT","Invalid value in yTrue at index 1","Некорректное значение yTrue на позиции 1"},
        {"Metrics.MedianAE(two,nan)","E_ARGUMENT","Invalid value in yPred at index 1","Некорректное значение yPred на позиции 1"}}){
        try{run(prefix+expected.call+";end.");check(false,"Expected a MedianAE failure");}
        catch(const abc::Error& failure){check(failure.code==expected.code && std::string(failure.what())==expected.english && failure.russian==expected.russian,"MedianAE must retain source validation order and localized messages");}
    }
    for(const auto statement:{"Metrics.MedianAE()","Metrics.MedianAE(one)","Metrics.MedianAE(one,two,3)","Metrics.MedianAE('bad',two)","Metrics.MedianAE&<integer>(one,two)","var saved:Vector->real:=Metrics.MedianAE","var saved:(Vector,Vector)->integer:=Metrics.MedianAE"})
        error([&]{(void)abc::compile(prefix+statement+";end.");},"E_TYPE");
    error([&]{(void)abc::compile(prefix+"Metrics.MedianAE:=nil;end.");});
    {
        const auto program=abc::compile("uses MetricsABC,LinearAlgebraML;function First:Vector;begin Write('A');Result:=nil;end;function Second:Vector;begin Write('B');Result:=nil;end;begin Metrics.MedianAE(First(),Second());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");check(output.str()=="AB","MedianAE must evaluate both inputs before validation");
    }
    try{run("uses MetricsABC,LinearAlgebraML;\nbegin\nvar saved:(Vector,Vector)->real:=Metrics.MedianAE;\nsaved(new Vector(0),new Vector(0));\nend.");check(false,"Expected a saved MedianAE failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==4 && std::string(failure.what())=="Empty dataset for MedianAbsoluteError","Saved MedianAE must retain its external invocation source site");}
    {
        const auto program=abc::compile("uses MetricsABC,LinearAlgebraML;begin var a:=new Vector(2000);var b:=new Vector(2000);Write('R');Metrics.MedianAE(a,b);end.");
        for(bool cancelled:{false,true}){
            abc::ExecutionOptions options;options.instruction_limit=cancelled ? 1000000 : 1000;
            std::istringstream input;std::ostringstream output;std::size_t polls=0;
            if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
            error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","MedianAE must honor instruction limits and cancellation while creating errors");
        }
        const auto invalid=abc::compile("uses MetricsABC,LinearAlgebraML;begin var a:=new Vector(20);var b:=new Vector(20);a[0]:=real.NaN;Write('R');Metrics.MedianAE(a,b);end.");
        abc::ExecutionOptions options;options.allocation_limit=64;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(invalid,input,output,options);},"E_LIMIT");check(output.str()=="R","MedianAE must allocate its error array before validating finite input values");
    }
    for(const auto& expected:std::initializer_list<Failure>{
        {"Metrics.LogLoss(nil,nil)","E_ARGUMENT","Argument yTrue is null","Аргумент yTrue равен nil"},
        {"Metrics.LogLoss(one,nil)","E_ARGUMENT","Argument yPred is null","Аргумент yPred равен nil"},
        {"Metrics.LogLoss(empty,one)","E_ML_DIMENSION","Dimension mismatch: 0 and 1","Размерности не совпадают: 0 и 1"},
        {"Metrics.LogLoss(empty,empty)","E_ARGUMENT","Empty dataset for LogLoss","Пустой набор данных для LogLoss"},
        {"Metrics.LogLoss(new Vector(Arr(0.5,real.NaN)),badPred)","E_ARGUMENT","Invalid value in yPred at index 0","Некорректное значение yPred на позиции 0"},
        {"Metrics.LogLoss(Arr(0.5),Arr(0.0))","E_ARGUMENT","Invalid class label: 0.5","Некорректная метка класса: 0.5"},
        {"Metrics.LogLoss(Arr(0.5),Arr(-0.2))","E_ARGUMENT","Invalid class label: 0.5","Некорректная метка класса: 0.5"},
        {"Metrics.LogLoss(Arr(0.0),Arr(-0.2))","E_ARGUMENT","Probability out of range [0,1]: -0.2","Вероятность вне диапазона [0,1]: -0.2"},
        {"Metrics.LogLoss(Arr(1.0),Arr(1.2))","E_ARGUMENT","Probability out of range [0,1]: 1.2","Вероятность вне диапазона [0,1]: 1.2"}}){
        try{run(prefix+expected.call+";end.");check(false,"Expected a LogLoss failure");}
        catch(const abc::Error& failure){check(failure.code==expected.code && std::string(failure.what())==expected.english && failure.russian==expected.russian,"LogLoss must preserve finite/label/probability validation order and exact localized values");}
    }
    for(const auto statement:{"Metrics.LogLoss()","Metrics.LogLoss(one)","Metrics.LogLoss(one,two,3)","Metrics.LogLoss('bad',two)","Metrics.LogLoss&<integer>(one,two)","var saved:Vector->real:=Metrics.LogLoss","var saved:(Vector,Vector)->integer:=Metrics.LogLoss"})
        error([&]{(void)abc::compile(prefix+statement+";end.");},"E_TYPE");
    error([&]{(void)abc::compile(prefix+"Metrics.LogLoss:=nil;end.");});
    {
        const auto program=abc::compile("uses MetricsABC,LinearAlgebraML;function First:Vector;begin Write('A');Result:=nil;end;function Second:Vector;begin Write('B');Result:=nil;end;begin Metrics.LogLoss(First(),Second());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");check(output.str()=="AB","LogLoss must evaluate both inputs before validation");
    }
    try{run("uses MetricsABC,LinearAlgebraML;\nbegin\nvar saved:(Vector,Vector)->real:=Metrics.LogLoss;\nsaved(Arr(0.5),Arr(-0.2));\nend.");check(false,"Expected a saved LogLoss failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==4 && std::string(failure.what())=="Invalid class label: 0.5","Saved LogLoss must retain its external invocation source site and label-before-probability order");}
    {
        const auto program=abc::compile("uses MetricsABC,LinearAlgebraML;begin var a:=new Vector(2000);var b:=new Vector(2000);Write('R');Metrics.LogLoss(a,b);end.");
        for(bool cancelled:{false,true}){
            abc::ExecutionOptions options;options.instruction_limit=cancelled ? 1000000 : 1000;
            std::istringstream input;std::ostringstream output;std::size_t polls=0;
            if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
            error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","LogLoss must honor instruction limits and cancellation");
        }
    }
    for(const auto& expected:std::initializer_list<Failure>{
        {"Metrics.ROC(nil,nil)","E_ARGUMENT","Argument yTrue is null","Аргумент yTrue равен nil"},
        {"Metrics.ROC(one,nil)","E_ARGUMENT","Argument yPred is null","Аргумент yPred равен nil"},
        {"Metrics.ROC(empty,one)","E_ML_DIMENSION","Dimension mismatch: 0 and 1","Размерности не совпадают: 0 и 1"},
        {"Metrics.ROC(empty,empty)","E_ARGUMENT","Empty dataset for ROC","Пустой набор данных для ROC"},
        {"Metrics.AUC(empty,empty)","E_ARGUMENT","Empty dataset for AUC","Пустой набор данных для AUC"},
        {"Metrics.ROC(two,two)","E_ARGUMENT","Division by zero in ROC","Деление на ноль в ROC"},
        {"Metrics.AUC(two,two)","E_ARGUMENT","Division by zero in ROC","Деление на ноль в ROC"},
        {"Metrics.ROC(Arr(0.5,real.NaN),Arr(real.PositiveInfinity,0.0))","E_ARGUMENT","Invalid value in yPred at index 0","Некорректное значение yPred на позиции 0"},
        {"Metrics.ROC(Arr(0.5,1.0),Arr(-0.2,0.0))","E_ARGUMENT","Invalid class label: 0.5","Некорректная метка класса: 0.5"},
        {"Metrics.AUC(Arr(0.0,1.0),Arr(-0.2,0.0))","E_ARGUMENT","Probability out of range [0,1]: -0.2","Вероятность вне диапазона [0,1]: -0.2"}}){
        try{run(prefix+expected.call+";end.");check(false,"Expected a ROC/AUC failure");}
        catch(const abc::Error& failure){check(failure.code==expected.code && std::string(failure.what())==expected.english && failure.russian==expected.russian,"ROC/AUC must preserve nil/shape/finite/label/probability/class validation order and localized values");}
    }
    for(const auto statement:{"Metrics.ROC()","Metrics.ROC(one)","Metrics.ROC(one,two,3)","Metrics.ROC('bad',two)","Metrics.ROC&<integer>(one,two)","var saved:(Vector,Vector)->real:=Metrics.ROC","var saved:(Vector,Vector)->(Vector,Vector):=Metrics.AUC","Metrics.AUC(one)"})
        error([&]{(void)abc::compile(prefix+statement+";end.");},"E_TYPE");
    for(const auto method:{"ROC","AUC"}){
        const auto evaluated=abc::compile("uses MetricsABC,LinearAlgebraML;function First:Vector;begin Write('A');Result:=nil;end;function Second:Vector;begin Write('B');Result:=nil;end;begin Metrics."+std::string(method)+"(First(),Second());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(evaluated,input,output);},"E_ARGUMENT");check(output.str()=="AB","ROC/AUC must evaluate both inputs before validation");
        try{run("uses MetricsABC,LinearAlgebraML;\nbegin\nvar saved:=Metrics."+std::string(method)+";\nsaved(Arr(0,0),Arr(0.2,0.8));\nend.");check(false,"Expected a saved ROC/AUC failure");}
        catch(const abc::Error& failure){check(failure.location.line==4 && failure.code=="E_ARGUMENT" && std::string(failure.what())=="Division by zero in ROC","Saved ROC/AUC must retain its external invocation source site");}
        const auto program=abc::compile("uses MetricsABC,LinearAlgebraML;begin var a:=new Vector(2000);var b:=new Vector(2000);for var i:=0 to 1999 do begin a[i]:=i mod 2;b[i]:=(i mod 10)/10;end;Write('R');Metrics."+std::string(method)+"(a,b);end.");
        for(bool cancelled:{false,true}){
            abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000000 : 100000;
            std::istringstream source;std::ostringstream destination;std::size_t polls=0;
            if(cancelled)options.cancelled=[&]{return destination.str()=="R" && ++polls>=80;};
            error([&]{abc::execute(program,source,destination,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(destination.str()=="R","ROC/AUC must honor instruction limits and cancellation");
        }
    }
    const std::string classification="uses MetricsABC;begin var empty:=new integer[0];var one:=Arr(1);var two:=Arr(0,1);";
    for(const auto& expected:std::initializer_list<Failure>{
        {"Metrics.Accuracy(nil,nil)","E_ARGUMENT","Argument yTrue is null","Аргумент yTrue равен nil"},
        {"Metrics.Accuracy(one,nil)","E_ARGUMENT","Argument yPred is null","Аргумент yPred равен nil"},
        {"Metrics.Accuracy(empty,one)","E_ML_DIMENSION","Dimension mismatch: 0 and 1","Размерности не совпадают: 0 и 1"},
        {"Metrics.Accuracy(empty,empty)","E_ARGUMENT","Empty dataset for Accuracy","Пустой набор данных для Accuracy"},
        {"Metrics.Precision(empty,empty)","E_ARGUMENT","Empty dataset for ConfusionMatrix","Пустой набор данных для ConfusionMatrix"},
        {"Metrics.Recall(one,one)","E_ML","This metric is available only for binary classification","Метрика доступна только для бинарной классификации"},
        {"Metrics.F1(Arr(0,1,2),Arr(0,1,2))","E_ML","This metric is available only for binary classification","Метрика доступна только для бинарной классификации"},
        {"Metrics.Specificity(one,nil)","E_ARGUMENT","Argument yPred is null","Аргумент yPred равен nil"},
        {"Metrics.BalancedAccuracy(empty,one)","E_ML_DIMENSION","Dimension mismatch: 0 and 1","Размерности не совпадают: 0 и 1"},
        {"Metrics.BalancedAccuracy(empty,empty)","E_ARGUMENT","Empty dataset for ConfusionMatrix","Пустой набор данных для ConfusionMatrix"}}){
        try{run(classification+expected.call+";end.");check(false,"Expected a classification metric failure");}
        catch(const abc::Error& failure){check(failure.code==expected.code && std::string(failure.what())==expected.english && failure.russian==expected.russian,"Classification metrics must preserve array validation, binary-class rules and localized errors");}
    }
    for(const auto statement:{"Metrics.Accuracy()","Metrics.Accuracy(one)","Metrics.Accuracy(one,two,3)","Metrics.Accuracy(Arr(0.5),two)","Metrics.Precision&<integer>(one,two)","var saved:(integer,integer)->real:=Metrics.Precision","var saved:(array of integer,array of integer)->integer:=Metrics.Accuracy","Metrics.Recall(one,two,42)"})
        error([&]{(void)abc::compile(classification+statement+";end.");},"E_TYPE");
    for(const auto method:{"Accuracy","Precision","Recall","F1","Specificity","BalancedAccuracy"}){
        const auto evaluated=abc::compile("uses MetricsABC;function First:array of integer;begin Write('A');Result:=nil;end;function Second:array of integer;begin Write('B');Result:=nil;end;begin Metrics."+std::string(method)+"(First(),Second());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(evaluated,input,output);},"E_ARGUMENT");check(output.str()=="AB","Classification metrics must evaluate both arrays before validation");
        try{run("uses MetricsABC;\nbegin\nvar saved:=Metrics."+std::string(method)+";\nsaved(new integer[0],new integer[0]);\nend.");check(false,"Expected a saved classification metric failure");}
        catch(const abc::Error& failure){check(failure.location.line==4 && failure.code=="E_ARGUMENT" && std::string(failure.what())==(std::string_view(method)=="Accuracy" ? "Empty dataset for Accuracy" : "Empty dataset for ConfusionMatrix"),"Saved classification metrics must retain their external invocation source site");}
        const auto program=abc::compile("uses MetricsABC;begin var a:=new integer[2000];var b:=new integer[2000];a[0]:=1;b[0]:=1;Write('R');Metrics."+std::string(method)+"(a,b);end.");
        for(bool cancelled:{false,true}){
            abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000000 : 1000;
            std::istringstream source;std::ostringstream destination;std::size_t polls=0;
            if(cancelled)options.cancelled=[&]{return destination.str()=="R" && ++polls>=80;};
            error([&]{abc::execute(program,source,destination,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(destination.str()=="R","Classification metrics must honor instruction limits and cancellation");
        }
    }
    {
        const auto program=abc::compile("uses MetricsABC;begin var a:=new integer[20];var b:=new integer[20];Writeln(Metrics.Accuracy(a,b));end.");
        abc::ExecutionOptions options;options.allocation_limit=64;std::istringstream input;std::ostringstream output;
        try{abc::execute(program,input,output,options);check(output.str()=="1\n","Accuracy must not allocate a result array");}
        catch(const abc::Error&){check(false,"Accuracy should fit its input-only allocation budget");}
        const auto binary=abc::compile("uses MetricsABC;begin var a:=new integer[20];var b:=new integer[20];b[0]:=1;Write('R');Metrics.Precision(a,b);end.");
        std::istringstream source;std::ostringstream destination;error([&]{abc::execute(binary,source,destination,options);},"E_LIMIT");check(destination.str()=="R","Binary classification must account for its label workspace");
    }
    for(const auto statement:{"var value:Averaging:=Rows","var value:=Averaging()","var value:=Averaging(0,1)","var value:=Averaging.Unknown","var value:=Low(Averaging)","var a:Averaging:=avMacro;var value:=Low(a)","var value:=High(Averaging)","avMacro:=avMicro"})
        error([&]{(void)abc::compile("uses MetricsABC;begin "+std::string(statement)+";end.");});
    error([]{(void)abc::compile("uses MetricsABC;type AvgAlias=Averaging;begin Writeln(Low(AvgAlias));end.");},"E_TYPE");
    error([]{(void)abc::compile("begin var value:Averaging;end.");},"E_UNSUPPORTED");
    error([]{(void)abc::compile("uses MetricsABC;type AvgAlias=Averaging;begin Writeln(High(AvgAlias));end.");},"E_TYPE");
    check(run("uses MetricsABC;begin Writeln(Averaging&<NoSuchType>(0));end.")=="avMacro\n","Metrics enum casts must retain the source intrinsic that ignores explicit generic syntax");
    check(run("uses MetricsABC;type CountAlias=integer;begin Writeln(CountAlias(9.7),'|',CountAlias(Ord(avWeighted)));end.")=="9|2\n","Scalar alias casts must keep user type names that shadow library enums");
    for(const auto& expected:std::initializer_list<Failure>{
        {"Metrics.Precision(nil,nil,avMacro)","E_ARGUMENT","Argument yTrue is null","Аргумент yTrue равен nil"},
        {"Metrics.Recall(one,nil,avMicro)","E_ARGUMENT","Argument yPred is null","Аргумент yPred равен nil"},
        {"Metrics.F1(empty,one,avWeighted)","E_ML_DIMENSION","Dimension mismatch: 0 and 1","Размерности не совпадают: 0 и 1"},
        {"Metrics.Precision(empty,empty,avMacro)","E_ARGUMENT","Empty dataset for ConfusionMatrix","Пустой набор данных для ConfusionMatrix"},
        {"Metrics.Recall(empty,empty,avMicro)","E_ARGUMENT","Empty dataset for ConfusionMatrix","Пустой набор данных для ConfusionMatrix"},
        {"Metrics.F1(empty,empty,Averaging(42))","E_ARGUMENT","Empty dataset for ConfusionMatrix","Пустой набор данных для ConfusionMatrix"}}){
        try{run(classification+expected.call+";end.");check(false,"Expected an averaging metric failure");}
        catch(const abc::Error& failure){check(failure.code==expected.code && std::string(failure.what())==expected.english && failure.russian==expected.russian,"Averaging metrics must construct and validate confusion data before mode dispatch");}
    }
    for(const auto statement:{"Metrics.Precision(one,two,42)","Metrics.Precision(one,two,Rows)","Metrics.Precision(one,two,avMacro,1)","Metrics.Recall(one,two,nil)","Metrics.F1&<integer>(one,two,avMacro)","var saved:(array of integer,array of integer,MatrixNormalization)->real:=Metrics.Precision","var saved:(array of integer,array of integer,Averaging)->integer:=Metrics.Recall","var saved:(array of integer,integer,Averaging)->real:=Metrics.F1"})
        error([&]{(void)abc::compile(classification+statement+";end.");},"E_TYPE");
    for(const auto method:{"Precision","Recall","F1"}){
        const auto evaluated=abc::compile("uses MetricsABC;function First:array of integer;begin Write('A');Result:=nil;end;function Second:array of integer;begin Write('B');Result:=nil;end;function Third:Averaging;begin Write('C');Result:=avMacro;end;begin Metrics."+std::string(method)+"(First(),Second(),Third());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(evaluated,input,output);},"E_ARGUMENT");check(output.str()=="ABC","Averaging metrics must evaluate all three arguments before validation");
        try{run("uses MetricsABC;\nbegin\nvar saved:(array of integer,array of integer,Averaging)->real:=Metrics."+std::string(method)+";\nsaved(new integer[0],new integer[0],avMacro);\nend.");check(false,"Expected a saved averaging metric failure");}
        catch(const abc::Error& failure){check(failure.location.line==4 && failure.code=="E_ARGUMENT" && std::string(failure.what())=="Empty dataset for ConfusionMatrix","Saved averaging metrics must retain their external invocation source site");}
        const auto program=abc::compile("uses MetricsABC;begin var a:=new integer[2000];var b:=new integer[2000];a[0]:=1;b[0]:=1;Write('R');Metrics."+std::string(method)+"(a,b,avMacro);end.");
        for(bool cancelled:{false,true}){
            abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000000 : 1000;
            std::istringstream source;std::ostringstream destination;std::size_t polls=0;
            if(cancelled)options.cancelled=[&]{return destination.str()=="R" && ++polls>=80;};
            error([&]{abc::execute(program,source,destination,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(destination.str()=="R","Averaging metrics must honor instruction limits and cancellation");
        }
    }
    {
        const auto program=abc::compile("uses MetricsABC;begin var a:=new integer[40];var b:=new integer[40];for var i:=0 to 39 do begin a[i]:=i;b[i]:=i;end;Write('R');Metrics.Precision(a,b,Averaging(42));end.");
        abc::ExecutionOptions options;options.allocation_limit=250;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str()=="R","Averaging metrics must account for the class matrix even with an unknown mode");
    }
    if(!failures)std::cout<<"Metrics static calls, validations, call sites and resources checked\n";
    return failures ? 1 : 0;
}
