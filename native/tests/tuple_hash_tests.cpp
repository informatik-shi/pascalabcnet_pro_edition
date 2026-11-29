#include "abc/core.hpp"
#include "../src/runtime_values.hpp"
#include "../src/equality.hpp"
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
    const auto program=abc::compile("type Pair=(integer,integer);begin var pairValue:Pair:=(1,2);var value:Object:=pairValue;end.");
    abc::Type tuple=abc::Type::invalid,object=abc::Type::invalid;
    for(std::size_t i=0;i<program.types.size();++i){
        if(program.types[i].kind==abc::CompoundKind::tuple)tuple=static_cast<abc::Type>(64+i);
        if(program.types[i].kind==abc::CompoundKind::boxed_object)object=static_cast<abc::Type>(64+i);
    }
    check(tuple!=abc::Type::invalid && object!=abc::Type::invalid,"Missing tuple/Object metadata");
    if(tuple==abc::Type::invalid || object==abc::Type::invalid)return 1;
    abc::Values values{program,5000};abc::ExecutionOptions options;
    auto pair=std::make_shared<abc::Aggregate>();pair->type=tuple;pair->nil=false;
    pair->items={values.cell(abc::Type::integer,std::int32_t{1}),values.cell(abc::Type::integer,std::int32_t{2})};
    const auto boxed=values.box_value(object,tuple,pair);
    check(abc::equality_hash(values,tuple,pair,options)==35,"Typed pair hash must match original Framework");
    const auto hash=[&]{return abc::equality_hash(values,object,boxed,options);};
    check(hash()==35,"Object pair hash must match its typed hash");
    check(abc::equality_hash(values,tuple,values.zero(tuple),options)==0,"Nil tuple hash must be zero");
    options.instruction_limit=2;error([&]{(void)hash();},"E_LIMIT");
    options={};int polls=0;options.cancelled=[&]{return ++polls==3;};
    auto textProgram=abc::compile("type Pair=(string,integer);begin var pairValue:Pair:=('text',2);var value:Object:=pairValue;end.");
    abc::Type textTuple=abc::Type::invalid,textObject=abc::Type::invalid;
    for(std::size_t i=0;i<textProgram.types.size();++i){
        if(textProgram.types[i].kind==abc::CompoundKind::tuple)textTuple=static_cast<abc::Type>(64+i);
        if(textProgram.types[i].kind==abc::CompoundKind::boxed_object)textObject=static_cast<abc::Type>(64+i);
    }
    abc::Values textValues{textProgram,5000};auto textPair=std::make_shared<abc::Aggregate>();textPair->type=textTuple;textPair->nil=false;
    textPair->items={textValues.cell(abc::Type::string,std::u16string(4096,u'x')),textValues.cell(abc::Type::integer,std::int32_t{2})};
    const auto textBox=textValues.box_value(textObject,textTuple,textPair);
    error([&]{(void)abc::equality_hash(textValues,textObject,textBox,options);},"E_CANCELLED");
    check(polls==3,"Tuple hashing must share cancellation/work through Object and string fields");
    if(!failures)std::cout<<"Exact typed/Object tuple hashes, nil and recursive work/cancellation checks passed\n";
    return failures ? 1 : 0;
}
