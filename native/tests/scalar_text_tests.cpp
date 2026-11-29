#include "abc/core.hpp"
#include "../src/string_builder.hpp"
#include "../src/composite_format.hpp"
#include "../src/number_format.hpp"
#include "../src/runtime_values.hpp"
#include <array>
#include <iostream>
#include <sstream>
#include <string_view>

namespace {
int failures=0;
template<class F> void error(F action,std::string_view expected){
    try{action();++failures;std::cerr<<"Expected "<<expected<<'\n';}
    catch(const abc::Error& caught){if(caught.code!=expected || caught.russian.empty()){
        ++failures;std::cerr<<"Expected bilingual "<<expected<<", got "<<caught.code<<": "<<caught.what()<<'\n';
    }}
}
std::string run(std::string_view source){
    auto program=abc::compile(source);std::istringstream input;std::ostringstream output;
    abc::execute(program,input,output);return output.str();
}
}
int main(){
    for(const auto source:{
        "begin var n:=1;Writeln(n.ToString(2));end.",
        "begin var n:=true;Writeln(n.ToString('G'));end.",
        "begin var s:='abc';Writeln(s.ToString('F2'));end.",
        "begin var n:=1;Writeln(n.ToString('D2','wrong provider'));end."})
        error([&]{(void)abc::compile(source);},"E_TYPE");
    error([]{(void)run("begin var s:string:=nil;Writeln(s.ToString);end.");},"E_NIL");
    error([]{(void)run("begin var n:=1;Writeln(n.ToString('Q2'));end.");},"E_FORMAT");
    error([]{(void)run("begin var n:=1;Writeln(n.ToString('C2'));end.");},"E_UNSUPPORTED");
    error([]{(void)run("begin Writeln(1bi.ToString('Q2'));end.");},"E_FORMAT");
    error([]{(void)run("begin Writeln(1bi.ToString('C2'));end.");},"E_UNSUPPORTED");
    {
        abc::ExecutionOptions options;options.instruction_limit=0;
        const auto big=abc::BigInteger::from_signed(-129);
        error([&]{(void)abc::format_big_number(big,u"X",{}, {},options);},"E_LIMIT");
        options.instruction_limit=1000;options.cancelled=[]{return true;};
        error([&]{(void)abc::format_big_number(big,u"D",{}, {},options);},"E_CANCELLED");
        auto program=abc::compile("begin Writeln(FormatSafe('{0:X}',Arr&<Object>(1bi)));end.");
        abc::Values values{program,1000};bool checked=false;
        auto code=program.code;
        for(const auto& routine:program.routines)code.insert(code.end(),routine.code.begin(),routine.code.end());
        for(const auto& instruction:code)if(instruction.op==abc::Op::encoding_call
            && (instruction.operand&255U)==static_cast<std::size_t>(abc::StringBuilderMethod::format_safe)){
            const auto array_type=static_cast<abc::Type>(instruction.operand>>8U);
            auto arguments=values.array(array_type,1);
            arguments->items[0]->value=values.box_value(abc::type_info(program,array_type).element,abc::Type::big_integer,big);
            const std::array<abc::Value,2> args{std::u16string(u"{0:X}"),arguments};
            // Enter FormatSafe directly, so cancellation occurs inside its
            // formatting catch boundary rather than at the VM's first poll.
            error([&]{(void)abc::string_builder_invoke(values,instruction.type,abc::StringBuilderMethod::format_safe,args,options);},"E_CANCELLED");
            options.cancelled={};options.instruction_limit=0;
            error([&]{(void)abc::string_builder_invoke(values,instruction.type,abc::StringBuilderMethod::format_safe,args,options);},"E_LIMIT");
            checked=true;
        }
        if(!checked){++failures;std::cerr<<"Missing FormatSafe boundary\n";}
        abc::NumberFormatSettings symbols;symbols.negative.assign(1'048'576,u'-');
        error([&]{(void)abc::format_big_number(big,u"D",symbols,{});},"E_LIMIT");
    }
    {
        auto program=abc::compile("var text:string:=nil;function Provider:NumberFormatInfo;begin Writeln('provider');Result:=nil;end;begin Writeln(text.ToString(Provider));end.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_NIL");
        if(output.str()!="provider\n"){++failures;std::cerr<<"Nil String.ToString must evaluate the provider first\n";}
    }
    {
        auto program=abc::compile("begin var n:=1;Writeln(n.ToString('D3'));end.");
        bool changed=false;
        for(auto& instruction:program.code)if(instruction.op==abc::Op::encoding_call
            && (instruction.operand&255U)==static_cast<std::size_t>(abc::StringBuilderMethod::scalar_text_reference)){
            instruction.operand=(instruction.operand&~std::size_t{255})|static_cast<std::size_t>(abc::StringBuilderMethod::scalar_text);changed=true;
        }
        if(!changed){++failures;std::cerr<<"Missing scalar receiver reference\n";}
        error([&]{abc::verify(program);},"E_BYTECODE");
    }
    if(!failures)std::cout<<"Scalar ToString signatures, nil order and reference bytecode checks passed\n";
    return failures ? 1 : 0;
}
