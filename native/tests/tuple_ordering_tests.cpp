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
    auto program=abc::compile("uses System,System.Collections.Generic;type Pair=(integer,integer);begin var value:=Comparer&<Pair>.Default;end.");
    abc::Type tuple=abc::Type::invalid;
    for(std::size_t i=0;i<program.types.size();++i)if(program.types[i].kind==abc::CompoundKind::tuple)tuple=static_cast<abc::Type>(64+i);
    check(tuple!=abc::Type::invalid,"Missing typed tuple metadata");if(tuple==abc::Type::invalid)return 1;
    abc::Values values{program,5000};abc::ExecutionOptions options;
    const auto pair=[&](std::int32_t first,std::int32_t second){
        auto value=std::make_shared<abc::Aggregate>();value->type=tuple;value->nil=false;
        value->items={values.cell(abc::Type::integer,first),values.cell(abc::Type::integer,second)};return abc::Value{value};
    };
    const auto first=pair(1,2),second=pair(1,3);
    const auto compare=[&]{return abc::comparison_value(values,tuple,first,second,true,false,options);};
    check(compare()==-1,"Tuple ordering must advance to the first different field");
    options.instruction_limit=3;error([&]{(void)compare();},"E_LIMIT");
    options={};int polls=0;options.cancelled=[&]{return ++polls==6;};error([&]{(void)compare();},"E_CANCELLED");
    check(polls==6,"Nested tuple comparison must poll cancellation through field dispatch");
    options={};values.remaining=0;error([&]{(void)compare();},"E_LIMIT");
    {
        auto source=abc::compile("uses System,System.Collections.Generic;type R=record number:integer;end;Pair=(integer,R);"
            "begin var entry:R;var first:Pair:=(0,entry);var second:Pair:=(1,entry);Writeln(Comparer&<Pair>.Default.Compare(first,second));"
            "first:=(1,entry);Writeln(Comparer&<Pair>.Default.Compare(first,second));end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(source,input,output);},"E_COMPARE");
        check(output.str()=="-1\n","Tuple comparison must short-circuit before a later noncomparable field");
    }
    {
        auto source=abc::compile("uses System,System.Collections.Generic;type Item=class(IComparable<Item>) public function CompareTo(other:Item):integer;begin Result:=0;end;end;Pair=(integer,Item);"
            "begin var first:Pair:=(1,new Item);var second:Pair:=(1,new Item);Writeln(Comparer&<Pair>.Default.Compare(first,second));end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(source,input,output);},"E_COMPARE");
    }
    if(!failures)std::cout<<"Tuple lexicographic fields, Object comparison contract, work/allocation and cancellation checks passed\n";
    return failures ? 1 : 0;
}
