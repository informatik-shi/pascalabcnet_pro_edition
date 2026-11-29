#include "abc/core.hpp"
#include "../src/string_slice_assignment.hpp"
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
        if(line)check(caught.location.line==line,"String slice error must report its current call site");
    }
}
}
int main(){
    for(const auto source:{"begin 'abcdef'.SystemSliceAssignment('XYZ',0,2,5);end.",
        "procedure Change(const value:string);begin value.SystemSliceAssignment('XYZ',0,2,5);end;begin end.",
        "begin var text:='abcdef';text.SystemSliceAssignment('XYZ',0);end.",
        "begin var text:='abcdef';text.SystemSliceAssignment('XYZ',0,2,5,'bad');end."})
        error([&]{(void)abc::compile(source);},"E_TYPE");
    std::array<abc::Value,7> arguments{std::u16string(u"abcdef"),std::u16string(u"XYZ"),std::int32_t{0},std::int32_t{2},std::int32_t{5},std::int32_t{1},std::int32_t{1}};
    {
        auto invalid=arguments;invalid[0]=abc::NilString{};
        error([&]{(void)abc::string_slice_assignment(invalid,{},{});},"E_ARGUMENT");
        invalid=arguments;invalid[1]=abc::NilString{};
        error([&]{(void)abc::string_slice_assignment(invalid,{},{});},"E_NIL");
        invalid[3]=std::int32_t{0};
        error([&]{(void)abc::string_slice_assignment(invalid,{},{});},"E_ARGUMENT");
        invalid=arguments;invalid[5]=std::int32_t{0};
        error([&]{(void)abc::string_slice_assignment(invalid,{},{});},"E_ARGUMENT");
        invalid=arguments;invalid[1]=std::u16string(u"X");
        error([&]{(void)abc::string_slice_assignment(invalid,{},{});},"E_ARGUMENT");
    }
    {
        abc::ExecutionOptions options;options.instruction_limit=0;
        error([&]{(void)abc::string_slice_assignment(arguments,{},options);},"E_LIMIT");
        options={};options.cancelled=[]{return true;};
        error([&]{(void)abc::string_slice_assignment(arguments,{},options);},"E_CANCELLED");
    }
    {
        auto partial=arguments;partial[1]=std::u16string(u"12345678");partial[2]=std::int32_t{4};partial[3]=std::int32_t{1};partial[4]=std::int32_t{9};
        auto target=std::make_shared<abc::Cell>(abc::Cell{abc::Type::string,std::u16string(u"abcdef")});
        error([&]{(void)abc::string_slice_assignment(partial,{}, {},target);},"E_BOUNDS");
        check(std::get<std::u16string>(target->value)==u"123456","Source writes preceding an invalid index must remain visible");
    }
    {
        auto program=abc::compile("begin\nvar text:='abcdef';\ntext.SystemSliceAssignment('XYZ',0,2,5);\ntext.SystemSliceAssignment('X',0,2,5);\nend.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_ARGUMENT",4);
        bool forged=false;
        for(auto& routine:program.routines)for(auto& instruction:routine.code)if(instruction.op==abc::Op::mutate_string){
            instruction.type=abc::Type::integer;forged=true;
        }
        check(forged,"Missing checked string mutation");
        error([&]{abc::verify(program);},"E_BYTECODE");
    }
    if(!failures)std::cout<<"String slice mutability, error order, partial writes, budgets and bytecode checks passed\n";
    return failures ? 1 : 0;
}
