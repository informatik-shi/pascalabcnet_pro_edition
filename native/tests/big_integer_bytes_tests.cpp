#include "abc/core.hpp"
#include "../src/big_integer_bytes.hpp"
#include "../src/runtime_values.hpp"
#include <array>
#include <iostream>
#include <limits>
#include <sstream>

namespace {
int failures=0;
void check(bool condition,const char* message){if(!condition){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view expected){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& caught){check(caught.code==expected && !caught.russian.empty(),"Wrong error code or missing Russian diagnostic");}
}
}
int main(){
    for(const auto source:{"begin var bytes:=new integer[1];var n:=new BigInteger(bytes);end.",
        "begin var n:=1bi.ToByteArray(1);end."})error([&]{(void)abc::compile(source);},"E_TYPE");
    {
        auto program=abc::compile("begin var bytes:array of byte:=nil;Writeln(new BigInteger(bytes));end.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_ARGUMENT");
    }
    auto program=abc::compile("begin var bytes:array of byte:=128bi.ToByteArray;var n:=new BigInteger(bytes);end.");
    abc::Values values{program,100'000};
    std::size_t encode=0,decode=0;
    for(const auto& instruction:program.code)if(instruction.op==abc::Op::encoding_call && instruction.type==abc::Type::big_integer){
        if((instruction.operand&255U)==static_cast<unsigned>(abc::BigIntegerBytesMethod::to_bytes))encode=instruction.operand;
        else decode=instruction.operand;
    }
    check(encode && decode,"Missing native BigInteger byte calls");
    if(!encode || !decode)return 1;
    const auto array_type=abc::big_integer_bytes_result(encode);
    for(const bool negative:{false,true}){
        auto number=abc::BigInteger::from_signed(1).shift_left(abc::BigInteger::max_bits-1);
        if(negative)number=number.negated();
        const std::array<abc::Value,1> number_args{number};
        const auto bytes=abc::big_integer_bytes_invoke(values,encode,number_args,{});
        const std::array<abc::Value,1> byte_args{bytes};
        check(std::get<abc::BigInteger>(abc::big_integer_bytes_invoke(values,decode,byte_args,{}))==number,"Maximum supported bit boundary must roundtrip");
    }
    {
        auto bytes=values.array(array_type,20'000);
        for(auto& cell:bytes->items)cell->value=std::uint8_t{255};
        const std::array<abc::Value,1> args{bytes};
        check(std::get<abc::BigInteger>(abc::big_integer_bytes_invoke(values,decode,args,{}))==abc::BigInteger::from_signed(-1),"Redundant sign extension must be accepted");
        abc::ExecutionOptions options;options.instruction_limit=100;
        error([&]{(void)abc::big_integer_bytes_invoke(values,decode,args,options);},"E_LIMIT");
        options={};options.cancelled=[]{return true;};
        error([&]{(void)abc::big_integer_bytes_invoke(values,decode,args,options);},"E_CANCELLED");
    }
    {
        auto bytes=values.array(array_type,abc::BigInteger::max_bits/8+1);bytes->items.back()->value=std::uint8_t{1};
        const std::array<abc::Value,1> args{bytes};
        error([&]{(void)abc::big_integer_bytes_invoke(values,decode,args,{});},"E_LIMIT");
    }
    {
        abc::Values exhausted{program,0};const std::array<abc::Value,1> args{abc::BigInteger::from_signed(1)};
        error([&]{(void)abc::big_integer_bytes_invoke(exhausted,encode,args,{});},"E_LIMIT");
    }
    for(const auto forged:{std::size_t{255},std::numeric_limits<std::size_t>::max(),std::size_t{1}<<8U}){
        auto invalid=program;
        for(auto& instruction:invalid.code)if(instruction.op==abc::Op::encoding_call && instruction.type==abc::Type::big_integer){instruction.operand=forged;break;}
        error([&]{abc::verify(invalid);},"E_BYTECODE");
    }
    if(!failures)std::cout<<"BigInteger byte types, limits, cancellation and bytecode checks passed\n";
    return failures ? 1 : 0;
}
