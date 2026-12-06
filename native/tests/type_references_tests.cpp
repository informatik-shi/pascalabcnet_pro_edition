#include "abc/core.hpp"
#include "../src/type_references.hpp"
#include <iostream>
#include <sstream>

namespace {
int failures=0;
void check(bool condition,const char* message){if(!condition){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view expected){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& caught){check(caught.code==expected && !caught.russian.empty(),"Wrong error or missing Russian diagnostic");}
}
}
int main(){
    for(const auto source:{"begin Writeln(ContainsReferenceTypes(1));end.","begin Writeln(ContainsReferenceTypes('integer'));end."})
        error([&]{(void)abc::compile(source);},"E_TYPE");
    {
        auto program=abc::compile("begin Writeln(ContainsReferenceTypes(nil));end.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_NIL");
    }
    {
        const auto typed=abc::compile("begin Writeln(typeof(integer));end.");
        std::istringstream input;std::ostringstream output;abc::ExecutionOptions limited;limited.output_limit=4;
        error([&]{abc::execute(typed,input,output,limited);},"E_LIMIT");
        abc::ExecutionOptions cancelled;cancelled.cancelled=[] {return true;};
        error([&]{abc::execute(typed,input,output,cancelled);},"E_CANCELLED");
    }
    abc::Program program;
    for(std::size_t i=0;i<1000;++i){
        const auto field=i==999 ? abc::Type::integer : static_cast<abc::Type>(65+i);
        program.types.push_back({"nested"+std::to_string(i),abc::CompoundKind::record,abc::Type::invalid,{{"field",field,false}}});
    }
    const abc::ReflectedType nested{static_cast<abc::Type>(64)};
    check(!abc::contains_reference_types(program,nested,{},{}),"Deep value-only records must not require native recursion");
    program.types.back().fields[0].type=abc::Type::string;
    check(abc::contains_reference_types(program,nested,{},{}),"A deeply nested String field must be found");
    abc::ExecutionOptions options;options.instruction_limit=10;
    error([&]{(void)abc::contains_reference_types(program,nested,{},options);},"E_LIMIT");
    options={};options.cancelled=[]{return true;};
    error([&]{(void)abc::contains_reference_types(program,nested,{},options);},"E_CANCELLED");
    program.types.back().fields[0].type=static_cast<abc::Type>(64);
    error([&]{(void)abc::contains_reference_types(program,nested,{},{});},"E_BYTECODE");
    error([&]{(void)abc::contains_reference_types(program,{static_cast<abc::Type>(4095)}, {},{});},"E_BYTECODE");
    error([&]{(void)abc::contains_reference_types(program,{}, {},{});},"E_NIL");
    check(abc::contains_reference_types(program,{abc::Type::big_integer},{},{}),"Source BigInteger contains its private bit-array reference");
    check(!abc::contains_reference_types(program,{abc::Type::real},{},{}),"Primitive Real has no references");
    if(!failures)std::cout<<"Type-reference signatures, deep records, nil, budgets and cycle checks passed\n";
    return failures ? 1 : 0;
}
