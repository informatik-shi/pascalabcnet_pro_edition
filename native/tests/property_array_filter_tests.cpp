#include "abc/core.hpp"
#include "../src/reflection.hpp"
#include "../src/runtime_values.hpp"
#include <array>
#include <iostream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
abc::Type array_type(const abc::Program& p,abc::Type element){
    for(std::size_t i=0;i<p.types.size();++i)if(p.types[i].kind==abc::CompoundKind::array && p.types[i].rank==1 && p.types[i].element==element)return static_cast<abc::Type>(64+i);
    return abc::Type::invalid;
}
}
int main(){
    std::string source="type A0=Object;B0=string;";
    for(int level=1;level<=20;++level)source+="A"+std::to_string(level)+"=array of A"+std::to_string(level-1)+";B"+std::to_string(level)+"=array of B"+std::to_string(level-1)+";";
    source+="Probe=class public function ReadIndex(value:A20):integer:=1;property Item[value:A20]:integer read ReadIndex;end;begin var p:=typeof(Probe).GetProperty('Item',Arr(typeof(B20)));end.";
    const auto program=abc::compile(source);
    abc::Type metadata=abc::Type::invalid,input=abc::Type::string;
    for(std::size_t i=0;i<program.types.size();++i)if(program.types[i].name==abc::property_info_class_name)metadata=static_cast<abc::Type>(64+i);
    for(int level=0;level<20;++level)input=array_type(program,input);
    const auto filters_type=array_type(program,abc::Type::type_descriptor);
    check(metadata!=abc::Type::invalid && input!=abc::Type::invalid && filters_type!=abc::Type::invalid && !program.instance_properties.empty(),"Missing closed array filter metadata");
    if(failures)return 1;
    for(int mode=0;mode<3;++mode){
        abc::ExecutionOptions options;int polls=0;
        if(mode==1)options.instruction_limit=8;
        if(mode==2)options.cancelled=[&]{return ++polls>8;};
        abc::Values values{program,options.allocation_limit,{0,5,1}};
        auto filters=values.array(filters_type,1,true);values.write(filters->items[0],abc::ReflectedType{input});
        const std::array<abc::Value,3> arguments{abc::ReflectedType{program.instance_properties[0].owner},std::u16string{u"Item"},filters};
        try{
            const auto result=abc::reflection_invoke(values,metadata,abc::ReflectionMethod::get_property_indices,arguments,options);
            check(mode==0 && !std::get<std::shared_ptr<abc::Aggregate>>(result)->nil,"Deep covariant filter must match with sufficient budget");
        }catch(const abc::Error& e){
            check(mode!=0 && e.code==(mode==1 ? "E_LIMIT" : "E_CANCELLED") && !e.russian.empty() && e.location.line==5,"Deep filter must respect limits and cancellation with bilingual diagnostics");
        }
    }
    if(!failures)std::cout<<"Deep array covariance filters, instruction budget and cancellation checked\n";
    return failures ? 1 : 0;
}
