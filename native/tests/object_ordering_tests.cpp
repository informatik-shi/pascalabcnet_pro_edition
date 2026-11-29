#include "abc/core.hpp"
#include "../src/runtime_values.hpp"
#include "../src/comparison.hpp"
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
    auto program=abc::compile("type R=record number:integer;end;begin var entry:R;var data:=Arr(1,2);var value:Object:=1;end.");
    abc::Type object=abc::Type::invalid,record=abc::Type::invalid,array=abc::Type::invalid;
    for(std::size_t i=0;i<program.types.size();++i){const auto& shape=program.types[i];
        if(shape.kind==abc::CompoundKind::boxed_object)object=static_cast<abc::Type>(64+i);
        if(shape.kind==abc::CompoundKind::record && shape.name=="r")record=static_cast<abc::Type>(64+i);
        if(shape.kind==abc::CompoundKind::array && shape.element==abc::Type::integer)array=static_cast<abc::Type>(64+i);
    }
    check(object!=abc::Type::invalid && record!=abc::Type::invalid && array!=abc::Type::invalid,"Missing closed comparison types");
    abc::Values values{program,5000};abc::ExecutionOptions options;
    const auto compare=[&](const abc::Value& left,const abc::Value& right){return abc::comparison_value(values,object,left,right,true,false,options);};
    const auto first=values.box_value(object,abc::Type::integer,std::int32_t{1});
    const auto second=values.box_value(object,abc::Type::integer,std::int32_t{2});
    check(compare(first,second)==-1,"Boxed integers must use their typed comparison");
    const auto wide=values.box_value(object,abc::Type::int64,std::int64_t{1});
    error([&]{(void)compare(first,wide);},"E_COMPARE");
    const auto a=values.box_value(object,record,values.zero(record));
    const auto b=values.box_value(object,record,values.zero(record));
    check(compare(a,a)==0,"A noncomparable value box still compares equal to itself by reference");
    error([&]{(void)compare(a,b);},"E_COMPARE");
    auto shared=values.array(array,1);
    const auto one=values.box_value(object,array,shared),two=values.box_value(object,array,shared);
    check(compare(one,two)==0,"Two boxes retaining the same array reference must compare equal");
    error([&]{(void)compare(one,values.box_value(object,array,values.array(array,1)));},"E_COMPARE");
    options.instruction_limit=0;error([&]{(void)compare(first,second);},"E_LIMIT");
    options={};int polls=0;options.cancelled=[&]{return ++polls==2;};
    error([&]{(void)compare(first,second);},"E_CANCELLED");
    check(polls==2,"Comparison must preserve cancellation through Object dispatch");
    {
        auto custom=abc::compile("uses System,System.Collections.Generic;type Item=class(IComparable<Item>) public function CompareTo(other:Item):integer;begin Result:=0;end;end;"
            "begin Writeln(Comparer&<Item>.Default.Compare(new Item,new Item));Writeln(Comparer&<Object>.Default.Compare(new Item,new Item));end.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(custom,input,output);},"E_COMPARE");
        check(output.str()=="0\n","Generic-only IComparable must remain distinct from Object's nongeneric contract");
    }
    if(!failures)std::cout<<"Object comparison type identity, reference fast path, generic-contract distinction and limits/cancellation passed\n";
    return failures ? 1 : 0;
}
