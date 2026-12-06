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
    {
        const std::string prefix="uses LinearAlgebraML;begin var a:=Matrix.Identity(2);var short:=new Vector(1);var rhs:=new Vector(2);var nan:=Matrix.Identity(2);nan[0,0]:=real.NaN;";
        struct Failure {const char* call;const char* code;const char* english;const char* russian;};
        for(const auto& expected:std::initializer_list<Failure>{
            {"SolveRidge(a,rhs,-1)","E_ARGUMENT","Lambda parameter must be >= 0","Параметр lambda должен быть >= 0"},
            {"SolveRidge(nil,nil,-1)","E_ARGUMENT","Lambda parameter must be >= 0","Параметр lambda должен быть >= 0"},
            {"SolveRidge(a,short,0)","E_ML_DIMENSION","Vector size mismatch: 1 and 2","Несоответствие длины вектора: 1 и 2"},
            {"SolveRidge(a,rhs,real.NaN)","E_ML_NOT_SPD","Matrix is not SPD","Матрица не является положительно определённой (SPD)"},
            {"SolveRidge(nan,rhs,1)","E_ML_NOT_SPD","Matrix is not SPD","Матрица не является положительно определённой (SPD)"},
            {"SolveRidge(new Matrix(0,2),new Vector(0),0)","E_ML_NOT_SPD","Matrix is not SPD","Матрица не является положительно определённой (SPD)"},
            {"SolveRidge(new Matrix(1,1),new Vector(1),0)","E_ML_NOT_SPD","Matrix is not SPD","Матрица не является положительно определённой (SPD)"}}){
            try{run(prefix+expected.call+";end.");check(false,"Expected a source SolveRidge failure");}
            catch(const abc::Error& failure){check(failure.code==expected.code && std::string(failure.what())==expected.english && failure.russian==expected.russian,"SolveRidge must preserve validation order and separate English/Russian diagnostics");}
        }
        error([&]{run(prefix+"SolveRidge(nil,rhs,0);end.");},"E_NIL");
        error([&]{run(prefix+"SolveRidge(a,nil,0);end.");},"E_NIL");
        for(const auto statement:{"SolveRidge()","SolveRidge(a)","SolveRidge(a,rhs,1,2)","SolveRidge(rhs,a,0)","SolveRidge(a,rhs,'bad')","SolveRidge&<integer>(a,rhs,1)","var saved:(Matrix,Vector)->Vector:=SolveRidge","var saved:(Matrix,Vector,integer)->Vector:=SolveRidge"})
            error([&]{(void)abc::compile(prefix+statement+";end.");},"E_TYPE");
        error([]{(void)abc::compile("begin SolveRidge(nil,nil,0);end.");},"E_NAME");
    }
    {
        const auto program=abc::compile("uses LinearAlgebraML;function First:Matrix;begin Write('A');Result:=nil;end;function Second:Vector;begin Write('B');Result:=nil;end;function Last:real;begin Write('L');Result:=-1;end;begin SolveRidge(First(),Second(),Last());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");check(output.str()=="ABL","SolveRidge must evaluate all arguments before validating lambda");
    }
    try{run("uses LinearAlgebraML;\nbegin\nvar saved:(Matrix,Vector,real)->Vector:=SolveRidge;\nsaved(nil,nil,-1);\nend.");check(false,"Expected a saved SolveRidge failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==4,"Saved SolveRidge must report its external invocation source site");}
    {
        const auto program=abc::compile("uses LinearAlgebraML;begin var a:=new Matrix(20,20);var b:=new Vector(20);Write('R');SolveRidge(a,b,1);end.");
        for(bool cancelled:{false,true}){
            abc::ExecutionOptions options;options.instruction_limit=cancelled ? 100000 : 1000;
            std::istringstream input;std::ostringstream output;std::size_t polls=0;
            if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
            error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","SolveRidge typed products must honor instruction limits and cancellation");
        }
        abc::ExecutionOptions options;options.allocation_limit=700;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str()=="R","SolveRidge must account for its independently allocated normal matrix");
    }
    {
        const auto program=abc::compile("uses LinearAlgebraML;begin SolveRidge(Matrix.Identity(1),new Vector(1));end.");bool found=false;
        for(const auto& routine:program.routines)if(routine.name=="$stdlib.linearalgebraml.solveridge"){
            found=true;check(routine.parameters.size()==3 && routine.parameters[2].type==abc::Type::real && routine.parameters[2].display_name=="lambda" && routine.parameters[2].reflected_default && std::get<double>(*routine.parameters[2].reflected_default)==0.0,"SolveRidge must retain its typed Real lambda=0 default metadata");
        }
        check(found,"Expected a statically typed native SolveRidge routine");
    }
    {
        const std::string prefix="uses LinearAlgebraML;begin var a:=Matrix.Identity(2);var short:=new Vector(1);var rhs:=new Vector(2);var zero:=new Matrix(2,2);var asym:=Matrix.Identity(2);asym[0,1]:=1;var nan:=Matrix.Identity(2);nan[0,0]:=real.NaN;var infinite:=Matrix.Identity(2);infinite[0,0]:=real.NegativeInfinity;";
        struct Failure {const char* call;const char* code;const char* english;const char* russian;};
        for(const auto& expected:std::initializer_list<Failure>{
            {"SolveAuto(new Matrix(1,2),short)","E_ARGUMENT","Matrix must be square","Матрица должна быть квадратной"},
            {"SolveAuto(a,short)","E_ML_DIMENSION","Vector size mismatch: 1 and 2","Несоответствие длины вектора: 1 и 2"},
            {"SolveAuto(asym,short)","E_ML_DIMENSION","Vector size mismatch: 1 and 2","Несоответствие длины вектора: 1 и 2"},
            {"SolveAuto(zero,rhs)","E_ML","Matrix is singular","Матрица вырождена"},
            {"SolveAuto(nan,rhs)","E_ML","Matrix is singular","Матрица вырождена"},
            {"SolveAuto(infinite,rhs)","E_ML","Matrix is singular","Матрица вырождена"}}){
            try{run(prefix+expected.call+";end.");check(false,"Expected a source SolveAuto failure");}
            catch(const abc::Error& failure){check(failure.code==expected.code && std::string(failure.what())==expected.english && failure.russian==expected.russian,"SolveAuto must retain validation errors and report the LU failure after an SPD fallback");}
        }
        error([&]{run(prefix+"SolveAuto(nil,rhs);end.");},"E_NIL");
        error([&]{run(prefix+"SolveAuto(a,nil);end.");},"E_NIL");
        for(const auto statement:{"SolveAuto()","SolveAuto(a)","SolveAuto(a,rhs,1)","SolveAuto(rhs,a)","SolveAuto&<integer>(a,rhs)","var saved:Vector->Vector:=SolveAuto","var saved:(Vector,Matrix)->Vector:=SolveAuto"})
            error([&]{(void)abc::compile(prefix+statement+";end.");},"E_TYPE");
        error([]{(void)abc::compile("begin SolveAuto(nil,nil);end.");},"E_NAME");
    }
    {
        const auto program=abc::compile("uses LinearAlgebraML;function First:Matrix;begin Write('A');Result:=new Matrix(1,2);end;function Second:Vector;begin Write('B');Result:=new Vector(1);end;begin SolveAuto(First(),Second());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");check(output.str()=="AB","SolveAuto must evaluate both arguments before choosing a solver");
    }
    try{run("uses LinearAlgebraML;\nbegin\nvar saved:(Matrix,Vector)->Vector:=SolveAuto;\nsaved(new Matrix(1,1),new Vector(1));\nend.");check(false,"Expected a saved SolveAuto LU failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ML" && failure.location.line==4,"Saved SolveAuto must report its external invocation source site after LU fallback");}
    try{run("uses LinearAlgebraML;\nbegin\nvar saved:(Matrix,Vector)->Vector:=SolveSPD;\nsaved(new Matrix(1,1),new Vector(1));\nend.");check(false,"Expected a saved SolveSPD failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ML_NOT_SPD" && failure.location.line==4,"SolveSPD must retain its external failure site when the private Cholesky attempt returns nil");}
    {
        const auto program=abc::compile("uses LinearAlgebraML;begin var a:=Matrix.Identity(20);var b:=new Vector(20);Write('R');SolveAuto(a,b);end.");
        for(bool cancelled:{false,true}){
            abc::ExecutionOptions options;options.instruction_limit=cancelled ? 100000 : 1000;
            std::istringstream input;std::ostringstream output;std::size_t polls=0;
            if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
            error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","SolveAuto must propagate instruction limits and cancellation without solver fallback");
        }
        abc::ExecutionOptions options;options.allocation_limit=700;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str()=="R","SolveAuto must propagate its Cholesky allocation failure");
    }
    {
        const std::string prefix="uses LinearAlgebraML;begin var a:=Matrix.Identity(2);var short:=new Vector(1);var rhs:=new Vector(2);var zero:=new Matrix(2,2);var tiny:=new Matrix(1,1);tiny[0,0]:=1e-15;var underflow:=new Matrix(1,1);underflow[0,0]:=1e-200;";
        struct Failure {const char* call;const char* code;const char* english;const char* russian;};
        for(const auto& expected:std::initializer_list<Failure>{
            {"SolveLeastSquaresQR(a,short)","E_ML_DIMENSION","Dimension mismatch: 2 and 1","Размерности не совпадают: 2 и 1"},
            {"SolveLeastSquaresQR(new Matrix(1,2),new Vector(0))","E_ML_DIMENSION","Dimension mismatch: 1 and 0","Размерности не совпадают: 1 и 0"},
            {"SolveLeastSquaresQR(new Matrix(1,2),short)","E_ARGUMENT","QR decomposition requires m >= n","Для QR-разложения требуется m >= n"},
            {"SolveLeastSquaresQR(new Matrix(0,1),new Vector(0))","E_ARGUMENT","QR decomposition requires m >= n","Для QR-разложения требуется m >= n"},
            {"SolveLeastSquaresQR(zero,rhs)","E_ARGUMENT","Matrix is singular or ill-conditioned","Матрица вырождена или плохо обусловлена"},
            {"SolveLeastSquaresQR(tiny,short)","E_ARGUMENT","Matrix is singular or ill-conditioned","Матрица вырождена или плохо обусловлена"},
            {"SolveLeastSquaresQR(underflow,short)","E_ARGUMENT","Matrix is singular or ill-conditioned","Матрица вырождена или плохо обусловлена"}}){
            try{run(prefix+expected.call+";end.");check(false,"Expected a source SolveLeastSquaresQR failure");}
            catch(const abc::Error& failure){check(failure.code==expected.code && std::string(failure.what())==expected.english && failure.russian==expected.russian,"SolveLeastSquaresQR must preserve source length-before-shape validation and both singularity thresholds");}
        }
        error([&]{run(prefix+"SolveLeastSquaresQR(nil,rhs);end.");},"E_NIL");
        error([&]{run(prefix+"SolveLeastSquaresQR(a,nil);end.");},"E_NIL");
        for(const auto statement:{"SolveLeastSquaresQR()","SolveLeastSquaresQR(a)","SolveLeastSquaresQR(a,rhs,1)","SolveLeastSquaresQR(rhs,a)","SolveLeastSquaresQR&<integer>(a,rhs)","var saved:Vector->Vector:=SolveLeastSquaresQR","var saved:(Vector,Matrix)->Vector:=SolveLeastSquaresQR"})
            error([&]{(void)abc::compile(prefix+statement+";end.");},"E_TYPE");
        error([&]{(void)abc::compile(prefix+"CheckMatrixFinite(a);end.");},"E_NAME");
        error([]{(void)abc::compile("begin SolveLeastSquaresQR(nil,nil);end.");},"E_NAME");
    }
    {
        const auto program=abc::compile("uses LinearAlgebraML;function First:Matrix;begin Write('A');Result:=new Matrix(1,2);end;function Second:Vector;begin Write('B');Result:=new Vector(0);end;begin SolveLeastSquaresQR(First(),Second());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ML_DIMENSION");check(output.str()=="AB","SolveLeastSquaresQR must evaluate both arguments before validating dimensions");
    }
    try{run("uses LinearAlgebraML;\nbegin\nvar saved:(Matrix,Vector)->Vector:=SolveLeastSquaresQR;\nsaved(new Matrix(1,2),new Vector(1));\nend.");check(false,"Expected a saved SolveLeastSquaresQR shape failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==4,"Saved SolveLeastSquaresQR must report its external invocation source site");}
    {
        const auto program=abc::compile("uses LinearAlgebraML;begin var a:=Matrix.Identity(20);var b:=new Vector(20);Write('R');SolveLeastSquaresQR(a,b);end.");
        for(bool cancelled:{false,true}){
            abc::ExecutionOptions options;options.instruction_limit=cancelled ? 100000 : 1000;
            std::istringstream input;std::ostringstream output;std::size_t polls=0;
            if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
            error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","SolveLeastSquaresQR typed reflectors must honor instruction limits and cancellation");
        }
        abc::ExecutionOptions options;options.allocation_limit=700;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str()=="R","SolveLeastSquaresQR must account for its independent R clone");
    }
    if(!failures)std::cout<<"Linear solver validation, call sites and resources checked\n";
    return failures ? 1 : 0;
}
