#include "abc/core.hpp"
#include "../src/runtime_values.hpp"
#include "../src/equality.hpp"
#include "../src/stdlib.hpp"
#include "../src/big_integer_runtime.hpp"
#include <cmath>
#include <iostream>

namespace {
int failures=0;
void check(bool condition,const char* message){if(!condition){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view expected){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& caught){check(caught.code==expected && !caught.russian.empty(),"Wrong error or missing Russian diagnostic");}
}
}
int main(){
    const auto program=abc::compile("begin var value:Object:=1;end.");abc::Type object=abc::Type::invalid;
    for(std::size_t i=0;i<program.types.size();++i)if(program.types[i].kind==abc::CompoundKind::boxed_object)object=static_cast<abc::Type>(64+i);
    check(object!=abc::Type::invalid,"Missing Object metadata");abc::Values values{program,5000};abc::ExecutionOptions options;
    const auto hash=[&](const abc::Value& value){return abc::equality_hash(values,object,value,options);};
    const auto checkHash=[&](abc::Type type,abc::Value value,std::int32_t expected){
        check(hash(values.box_value(object,type,std::move(value)))==expected,"Boxed scalar hash differs from original Framework oracle");
    };
    checkHash(abc::Type::smallint,std::int16_t{1},65537);
    checkHash(abc::Type::shortint,std::int8_t{-1},255);
    checkHash(abc::Type::character,char16_t{u'A'},4259905);
    checkHash(abc::Type::int64,std::int64_t{4294967296LL},1);
    checkHash(abc::Type::real,1.5,1073217536);
    checkHash(abc::Type::single,1.5F,1069547520);
    checkHash(abc::Type::string,std::u16string(u"hello"),-327419862);
    checkHash(abc::Type::big_integer,abc::parse_big(u"123456789012345678901234567890",{}),-1542267383);
    const auto parsed=abc::stdlib::try_parse_number(abc::Type::single,std::u16string(u"NaN"),{});
    check(parsed.has_value() && std::signbit(std::get<float>(*parsed)),"Default Single NaN sign must match Framework");
    if(parsed)checkHash(abc::Type::single,*parsed,-4194304);
    check(hash(values.zero(object))==0,"Nil Object hash must be zero");
    const auto text=values.box_value(object,abc::Type::string,std::u16string(4096,u'x'));
    options.instruction_limit=0;error([&]{(void)hash(text);},"E_LIMIT");
    options={};int polls=0;options.cancelled=[&]{return ++polls==3;};
    error([&]{(void)hash(text);},"E_CANCELLED");
    check(polls==3,"Scalar hash must retain cancellation through its Object dispatch");
    if(!failures)std::cout<<"Original boxed scalar hash numbers, NaN sign, nil and nested cancellation/work checks passed\n";
    return failures ? 1 : 0;
}
