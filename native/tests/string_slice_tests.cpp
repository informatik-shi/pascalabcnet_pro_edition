#include "abc/core.hpp"
#include "../src/string_slice.hpp"
#include <array>
#include <iostream>
#include <sstream>

namespace {
int failures=0;
void check(bool condition,const char* message){if(!condition){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view expected,int line=0){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& caught){
        if(caught.code!=expected || caught.russian.empty()){
            check(false,"Wrong error or missing Russian diagnostic");
            std::cerr<<"Expected "<<expected<<", got "<<caught.code<<": "<<caught.what()<<'\n';
        }
        if(line)check(caught.location.line==line,"Slice error must report its current call site");
    }
}
}
int main(){
    for(const auto source:{"begin Writeln('abcdef'.SystemSlice(0,2));end.",
        "begin Writeln('abcdef'.SystemSlice(0,2,5,'bad'));end.",
        "begin Writeln('abcdef'.SystemSlice('bad',2,5));end."})
        error([&]{(void)abc::compile(source);},"E_TYPE");
    const std::array<abc::Value,6> valid{std::u16string(u"abcdef"),std::int32_t{0},std::int32_t{2},std::int32_t{5},std::int32_t{1},std::int32_t{1}};
    check(std::get<std::u16string>(abc::string_slice(valid,{},{}))==u"bcd","Wrong slice");
    {
        auto args=valid;args[0]=abc::NilString{};args[4]=std::int32_t{0};
        error([&]{(void)abc::string_slice(args,{},{});},"E_NIL");
        args=valid;args[2]=std::int32_t{0};args[4]=std::int32_t{0};
        error([&]{(void)abc::string_slice(args,{},{});},"E_ARGUMENT");
        args[4]=std::int32_t{1};error([&]{(void)abc::string_slice(args,{},{});},"E_RANGE");
        args=valid;args[3]=std::int32_t{9};error([&]{(void)abc::string_slice(args,{},{});},"E_RANGE");
        args=valid;args[1]=std::int32_t{4};args[2]=std::int32_t{0};args[3]=std::int32_t{0};
        error([&]{(void)abc::string_slice(args,{},{});},"E_RANGE");
        args[4]=std::int32_t{2};
        check(std::get<std::u16string>(abc::string_slice(args,{},{})).empty(),"Nonunit empty slices must not validate an unused character index");
        args=valid;args[1]=std::int32_t{4};args[2]=std::int32_t{1};args[3]=std::int32_t{9};args[4]=std::int32_t{2};
        error([&]{(void)abc::string_slice(args,{},{});},"E_BOUNDS");
    }
    {
        abc::ExecutionOptions options;options.instruction_limit=0;
        error([&]{(void)abc::string_slice(valid,{},options);},"E_LIMIT");
        options={};options.cancelled=[]{return true;};
        error([&]{(void)abc::string_slice(valid,{},options);},"E_CANCELLED");
    }
    {
        auto program=abc::compile("begin\nWriteln('abcdef'.SystemSlice(0,2,5));\nWriteln('abcdef'.SystemSlice(0,0,5));\nend.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_RANGE",3);
        check(output.str()=="bcd\n","Earlier output must survive a later slice error");
        bool forged=false;
        for(auto& instruction:program.code)if(instruction.op==abc::Op::call_builtin && instruction.type==abc::Type::string){instruction.type=abc::Type::integer;forged=true;}
        check(forged,"Missing typed native slice call");
        error([&]{abc::verify(program);},"E_BYTECODE");
    }
    if(!failures)std::cout<<"String slice bounds, nil/step error order, budgets, source locations and bytecode checks passed\n";
    return failures ? 1 : 0;
}
