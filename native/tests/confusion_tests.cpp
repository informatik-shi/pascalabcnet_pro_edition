#include "abc/core.hpp"
#include <iostream>
#include <sstream>
#include <source_location>

namespace {
int failures=0;
void check(bool value,const char* message){if(!value){++failures;std::cerr<<message<<'\n';}}
std::string run(std::string_view source){auto program=abc::compile(source);std::istringstream input;std::ostringstream output;abc::execute(program,input,output);return output.str();}
template<class F> void error(F action,std::string_view code={},std::source_location at=std::source_location::current()){
    try{action();++failures;std::cerr<<"Missing ConfusionMatrix error at "<<at.line()<<'\n';}
    catch(const abc::Error& failure){if((!code.empty() && failure.code!=code) || failure.russian.empty()){++failures;std::cerr<<"Wrong ConfusionMatrix error at "<<at.line()<<": "<<failure.what()<<'\n';}}
}
}
int main(){
    struct Failure{const char* statement;const char* code;const char* english;const char* russian;};
    for(const auto& expected:std::initializer_list<Failure>{
        {"new ConfusionMatrix(nil,nil)","E_ARGUMENT","Argument yTrue is null","Аргумент yTrue равен nil"},
        {"new ConfusionMatrix(Arr(0),nil)","E_ARGUMENT","Argument yPred is null","Аргумент yPred равен nil"},
        {"new ConfusionMatrix(new integer[0],Arr(0))","E_ML_DIMENSION","Dimension mismatch: 0 and 1","Размерности не совпадают: 0 и 1"},
        {"new ConfusionMatrix(new integer[0],new integer[0])","E_ARGUMENT","Empty dataset for ConfusionMatrix","Пустой набор данных для ConfusionMatrix"},
        {"new ConfusionMatrix(Arr(0,1),Arr(0,1),Arr('name'))","E_ARGUMENT","Class names count (1) does not match class count (2)","Число имён классов (1) не совпадает с числом классов (2)"},
        {"cm.GetLabel(-1)","E_RANGE","Argument c is out of range: -1","Аргумент c имеет недопустимое значение: -1"},
        {"cm.GetClassDisplayName(3)","E_RANGE","Argument c is out of range: 3","Аргумент c имеет недопустимое значение: 3"},
        {"cm.GetIndex(17)","E_ARGUMENT","Invalid class label: 17","Некорректная метка класса: 17"},
        {"Writeln(cm.TP)","E_ML","This metric is available only for binary classification","Метрика доступна только для бинарной классификации"},
        {"cm.F1ForClass(3)","E_RANGE","Argument c is out of range: 3","Аргумент c имеет недопустимое значение: 3"}}){
        try{run("uses MetricsABC;begin var cm:=new ConfusionMatrix(Arr(0,1,2),Arr(0,1,2));"+std::string(std::string_view(expected.statement).starts_with("new ") ? "var invalid:=" : "")+expected.statement+";end.");check(false,"Expected localized validation failure");}
        catch(const abc::Error& failure){const bool matched=failure.code==expected.code && std::string(failure.what())==expected.english && failure.russian==expected.russian;check(matched,"ConfusionMatrix validation order and localized reason must match source");if(!matched)std::cerr<<expected.statement<<": "<<failure.code<<" | "<<failure.what()<<" | "<<failure.russian<<'\n';}
    }
    for(const auto statement:{"new ConfusionMatrix()","new ConfusionMatrix(Arr(0))","new ConfusionMatrix(Arr(0.0),Arr(0))","cm.Labels:=Arr(1)","cm.Matrix:=new integer[1,1]","cm.ClassCount:=7","cm.GetLabel&<integer>(0)","var saved:real->integer:=cm.GetIndex","Writeln(cm.fClassCount)","Writeln(cm.fMatrix)","Writeln(cm.fLabels)","Writeln(cm.fClassNames)","Writeln(cm.fLabelToIndex)"})
        error([&]{(void)abc::compile("uses MetricsABC;begin var cm:=new ConfusionMatrix(Arr(0,1),Arr(0,1));"+std::string(std::string_view(statement).starts_with("new ") ? "var invalid:=" : "")+statement+";end.");});
    error([]{(void)abc::compile("begin var cm:=new ConfusionMatrix(Arr(0),Arr(0));end.");});
    {
        auto program=abc::compile("uses MetricsABC;function First:array of integer;begin Write('A');Result:=nil;end;function Second:array of integer;begin Write('B');Result:=nil;end;function Names:array of string;begin Write('C');Result:=nil;end;begin var cm:=new ConfusionMatrix(First(),Second(),Names());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");check(output.str()=="ABC","Constructor must evaluate all arguments before nil validation");
    }
    try{run("uses MetricsABC;\nbegin\nvar cm:=new ConfusionMatrix(Arr(0,1),Arr(0,1));\nvar saved:integer->integer:=cm.GetLabel;\nsaved(-1);\nend.");check(false,"Expected saved method error");}
    catch(const abc::Error& failure){check(failure.code=="E_RANGE" && failure.location.line==5,"Saved class methods must retain external invocation sites");}
    error([]{run("uses MetricsABC;begin var cm:ConfusionMatrix:=nil;cm.GetLabel(0);end.");},"E_NIL");
    for(bool cancelled:{false,true}){
        auto program=abc::compile("uses MetricsABC;begin var a:=new integer[2000];var b:=new integer[2000];Write('R');var cm:=new ConfusionMatrix(a,b);end.");
        abc::ExecutionOptions options;options.instruction_limit=cancelled ? 1000000 : 1000;
        std::istringstream input;std::ostringstream output;std::size_t polls=0;
        if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
        error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","Confusion construction must honor cancellation and instruction limits");
    }
    {
        auto program=abc::compile("uses MetricsABC;begin var a:=new integer[20];for var i:=0 to 19 do a[i]:=i;var cm:=new ConfusionMatrix(a,a);Write('R');Writeln(cm.ToString(Rows,true));end.");
        abc::ExecutionOptions options;options.allocation_limit=2000;
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str()=="R","Formatting must account for its copied matrix and string storage after construction");
        options.allocation_limit=1000000;std::size_t polls=0;std::istringstream source;std::ostringstream destination;
        options.cancelled=[&]{return destination.str()=="R" && ++polls>=80;};error([&]{abc::execute(program,source,destination,options);},"E_CANCELLED");check(destination.str()=="R","Table formatting must remain cancellable");
    }
    if(failures)std::cerr<<failures<<" ConfusionMatrix checks failed\n";
    return failures ? 1 : 0;
}
