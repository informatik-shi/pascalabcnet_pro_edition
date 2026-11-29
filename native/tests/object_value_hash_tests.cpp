#include "abc/core.hpp"
#include "../src/runtime_values.hpp"
#include "../src/value_hash.hpp"
#include <iostream>
#include <limits>

namespace {
int failures=0;
void check(bool condition,const char* message){if(!condition){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view expected){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& caught){check(caught.code==expected && !caught.russian.empty(),"Wrong error or missing Russian diagnostic");}
}
}
int main(){
    const auto program=abc::compile("type E=(A,B);begin var value:Object:=E.A;end.");
    abc::Type object=abc::Type::invalid,enumeration=abc::Type::invalid;
    for(std::size_t i=0;i<program.types.size();++i){
        if(program.types[i].kind==abc::CompoundKind::boxed_object)object=static_cast<abc::Type>(64+i);
        if(program.types[i].kind==abc::CompoundKind::enumeration)enumeration=static_cast<abc::Type>(64+i);
    }
    check(object!=abc::Type::invalid && enumeration!=abc::Type::invalid,"Missing closed Object/enum metadata");
    abc::Values values{program,1000};abc::ExecutionOptions options;
    const auto equal=[&](const abc::Value& left,const abc::Value& right){abc::ValueHashWork work{values,options};return abc::value_equal(work,left,right);};
    const auto hash=[&](const abc::Value& value){abc::ValueHashWork work{values,options};return abc::value_hash(work,value);};
    const auto first=values.box_value(object,abc::Type::integer,std::int32_t{1});
    const auto second=values.box_value(object,abc::Type::integer,std::int32_t{1});
    const auto wide=values.box_value(object,abc::Type::int64,std::int64_t{1});
    check(equal(first,second) && hash(first)==hash(second),"Equal boxed integers need equal key hashes");
    check(!equal(first,wide),"Boxed numeric runtime types must remain distinct");
    const auto enumA=values.box_value(object,enumeration,abc::EnumValue{enumeration,0});
    const auto enumB=values.box_value(object,enumeration,abc::EnumValue{enumeration,0});
    check(values.equal(enumA,enumA) && !values.equal(enumA,enumB),"Object enum identity must be safe and distinct from key equality");
    check(equal(enumA,enumB) && hash(enumA)==hash(enumB),"Equal enum boxes must be equal keys");
    const auto nanA=values.box_value(object,abc::Type::single,std::numeric_limits<float>::quiet_NaN());
    const auto nanB=values.box_value(object,abc::Type::single,std::numeric_limits<float>::quiet_NaN());
    check(equal(nanA,nanB) && hash(nanA)==hash(nanB),"Boxed NaN equality and hashing must agree");
    {
        options.instruction_limit=1;
        error([&]{(void)hash(first);},"E_LIMIT");
        options={};int polls=0;options.cancelled=[&]{return ++polls==2;};
        const auto text=values.box_value(object,abc::Type::string,std::u16string(4096,u'x'));
        error([&]{(void)hash(text);},"E_CANCELLED");
        check(polls==2,"Boxed string hashing must poll cancellation inside its content");
    }
    if(!failures)std::cout<<"Boxed key value equality, runtime type identity, enum object identity and recursive work/cancellation checks passed\n";
    return failures ? 1 : 0;
}
