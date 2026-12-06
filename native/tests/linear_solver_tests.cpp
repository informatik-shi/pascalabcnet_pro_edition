#include "abc/core.hpp"
#include <iostream>
#include <sstream>
#include <source_location>
#include <initializer_list>
namespace {
int failures=0;
void check(bool value,const char* message){if(!value){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view code={},std::source_location location=std::source_location::current()){
    try{action();std::cerr<<"Missing diagnostic "<<code<<" at test line "<<location.line()<<'\n';check(false,"Expected a linear solver diagnostic");}
    catch(const abc::Error& failure){
        const bool valid=(code.empty() || failure.code==code) && !failure.russian.empty();
        if(!valid)std::cerr<<"Actual diagnostic at test line "<<location.line()<<": "<<failure.code<<" "<<failure.what()<<'\n';
        check(valid,"Wrong or untranslated linear solver diagnostic");
    }
}
std::string run(std::string_view source,std::string_view input={}){
    auto program=abc::compile(source);std::istringstream in{std::string(input)};std::ostringstream out;
    abc::execute(program,in,out);return out.str();
}
}
int main(){
    {
        const std::string prefix="uses LinearAlgebraML;begin var a:=Matrix.Identity(2);var short:=new Vector(1);var rhs:=new Vector(2);var rectangle:=new Matrix(1,2);var asym:=Matrix.Identity(2);asym[0,1]:=1;var indefinite:=Matrix.Identity(2);indefinite[1,1]:=-1;var zero:=new Matrix(1,1);var nan:=Matrix.Identity(2);nan[0,0]:=real.NaN;";
        struct Failure {const char* call;const char* code;const char* english;const char* russian;};
        for(const auto& expected:std::initializer_list<Failure>{
            {"SolveSPD(rectangle,short)","E_ARGUMENT","Matrix must be square","Матрица должна быть квадратной"},
            {"SolveSPD(a,short)","E_ML_DIMENSION","Vector size mismatch: 1 and 2","Несоответствие длины вектора: 1 и 2"},
            {"SolveSPD(asym,short)","E_ML_DIMENSION","Vector size mismatch: 1 and 2","Несоответствие длины вектора: 1 и 2"},
            {"SolveSPD(asym,rhs)","E_ML_NOT_SPD","Matrix is not SPD","Матрица не является положительно определённой (SPD)"},
            {"SolveSPD(indefinite,rhs)","E_ML_NOT_SPD","Matrix is not SPD","Матрица не является положительно определённой (SPD)"},
            {"SolveSPD(zero,short)","E_ML_NOT_SPD","Matrix is not SPD","Матрица не является положительно определённой (SPD)"},
            {"SolveSPD(nan,rhs)","E_ML_NOT_SPD","Matrix is not SPD","Матрица не является положительно определённой (SPD)"}}){
            try{run(prefix+expected.call+";end.");check(false,"Expected a source SolveSPD failure");}
            catch(const abc::Error& failure){check(failure.code==expected.code && std::string(failure.what())==expected.english && failure.russian==expected.russian,"SolveSPD must preserve source validation order and provide separate English and Russian diagnostics");}
        }
        error([&]{run(prefix+"SolveSPD(nil,rhs);end.");},"E_NIL");
        error([&]{run(prefix+"SolveSPD(a,nil);end.");},"E_NIL");
        for(const auto statement:{"SolveSPD()","SolveSPD(a)","SolveSPD(a,rhs,1)","SolveSPD(rhs,a)","SolveSPD&<integer>(a,rhs)","var saved:Vector->Vector:=SolveSPD","var saved:(Vector,Matrix)->Vector:=SolveSPD"})
            error([&]{(void)abc::compile(prefix+statement+";end.");},"E_TYPE");
        error([&]{(void)abc::compile(prefix+"Cholesky(a);end.");},"E_NAME");
        error([]{(void)abc::compile("begin SolveSPD(nil,nil);end.");},"E_NAME");
    }
    {
        const auto program=abc::compile("uses LinearAlgebraML;function First:Matrix;begin Write('A');Result:=new Matrix(1,2);end;function Second:Vector;begin Write('B');Result:=new Vector(1);end;begin SolveSPD(First(),Second());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");check(output.str()=="AB","SolveSPD must evaluate both arguments in source order before validation");
    }
    try{run("uses LinearAlgebraML;\nbegin\nvar saved:(Matrix,Vector)->Vector:=SolveSPD;\nsaved(new Matrix(1,2),new Vector(1));\nend.");check(false,"Expected a saved SolveSPD failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==4,"Saved SolveSPD must report its external invocation source site");}
    {
        const auto program=abc::compile("uses LinearAlgebraML;begin var a:=Matrix.Identity(20);var b:=new Vector(20);Write('R');SolveSPD(a,b);end.");
        for(bool cancelled:{false,true}){
            abc::ExecutionOptions options;options.instruction_limit=cancelled ? 100000 : 1000;
            std::istringstream input;std::ostringstream output;std::size_t polls=0;
            if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
            error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","SolveSPD typed loops must honor instruction limits and cancellation");
        }
        abc::ExecutionOptions options;options.allocation_limit=1000;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str()=="R","SolveSPD must account for its independent factor allocation");
    }
    {
        const std::string prefix="uses LinearAlgebraML;begin var a:=Matrix.Identity(2);var short:=new Vector(1);var rhs:=new Vector(2);var rectangle:=new Matrix(1,2);var zero:=new Matrix(2,2);var rank1:=new Matrix(2,2);rank1[0,0]:=1;rank1[0,1]:=2;rank1[1,0]:=2;rank1[1,1]:=4;var nan:=Matrix.Identity(2);nan[0,0]:=real.NaN;var infinite:=Matrix.Identity(2);infinite[0,0]:=real.PositiveInfinity;";
        struct Failure {const char* call;const char* code;const char* english;const char* russian;};
        for(const auto& expected:std::initializer_list<Failure>{
            {"Solve(rectangle,short)","E_ARGUMENT","Matrix must be square","Матрица должна быть квадратной"},
            {"Solve(a,short)","E_ML_DIMENSION","Vector size mismatch: 1 and 2","Несоответствие длины вектора: 1 и 2"},
            {"Solve(zero,short)","E_ML_DIMENSION","Vector size mismatch: 1 and 2","Несоответствие длины вектора: 1 и 2"},
            {"Solve(zero,rhs)","E_ML","Matrix is singular","Матрица вырождена"},
            {"Solve(rank1,rhs)","E_ML","Matrix is singular","Матрица вырождена"},
            {"Solve(nan,rhs)","E_ML","Matrix is singular","Матрица вырождена"},
            {"Solve(infinite,rhs)","E_ML","Matrix is singular","Матрица вырождена"}}){
            try{run(prefix+expected.call+";end.");check(false,"Expected a source Solve failure");}
            catch(const abc::Error& failure){check(failure.code==expected.code && std::string(failure.what())==expected.english && failure.russian==expected.russian,"Solve must preserve validation order, singularity checks and bilingual messages");}
        }
        error([&]{run(prefix+"Solve(nil,rhs);end.");},"E_NIL");
        error([&]{run(prefix+"Solve(a,nil);end.");},"E_NIL");
        for(const auto statement:{"Solve()","Solve(a)","Solve(a,rhs,1)","Solve(rhs,a)","Solve&<integer>(a,rhs)","var saved:Vector->Vector:=Solve","var saved:(Vector,Matrix)->Vector:=Solve"})
            error([&]{(void)abc::compile(prefix+statement+";end.");},"E_TYPE");
        error([&]{(void)abc::compile(prefix+"LUDecompose(a);end.");},"E_NAME");
        error([]{(void)abc::compile("begin Solve(nil,nil);end.");},"E_NAME");
    }
    {
        const auto program=abc::compile("uses LinearAlgebraML;function First:Matrix;begin Write('A');Result:=new Matrix(1,2);end;function Second:Vector;begin Write('B');Result:=new Vector(1);end;begin Solve(First(),Second());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");check(output.str()=="AB","Solve must evaluate both arguments in source order before validation");
    }
    try{run("uses LinearAlgebraML;\nbegin\nvar saved:(Matrix,Vector)->Vector:=Solve;\nsaved(new Matrix(1,2),new Vector(1));\nend.");check(false,"Expected a saved Solve failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==4,"Saved Solve must report its external invocation source site");}
    {
        const auto program=abc::compile("uses LinearAlgebraML;begin var a:=Matrix.Identity(20);var b:=new Vector(20);Write('R');Solve(a,b);end.");
        for(bool cancelled:{false,true}){
            abc::ExecutionOptions options;options.instruction_limit=cancelled ? 100000 : 1000;
            std::istringstream input;std::ostringstream output;std::size_t polls=0;
            if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
            error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","Solve typed loops must honor instruction limits and cancellation");
        }
        abc::ExecutionOptions options;options.allocation_limit=700;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str()=="R","Solve must account for its independent LU clone");
    }
    if(!failures)std::cout<<"Linear solver validation, call sites and resources checked\n";
    return failures ? 1 : 0;
}
