#include "graph_planar.hpp"
#include "floating_parse.hpp"
#include "composite_format.hpp"
#include "number_format.hpp"
#include "stdlib.hpp"
#include "runtime_values.hpp"

namespace abc {
std::u16string graph_planar_text(const Aggregate& value,const NumberFormatSettings& format,SourceLocation at){
    auto first=format_number(value.items[0]->value,Type::real,{},format,at);
    const auto second=format_number(value.items[1]->value,Type::real,{},format,at);
    if(first.size()+1+second.size()>1048576)throw runtime_error(RuntimeError::string_limit,at);
    first+=!format.decimal.empty() && format.decimal.front()==u',' ? u';' : u',';
    first+=second;return first;
}

std::array<double,2> parse_graph_planar(const Value& input,SourceLocation at,const ExecutionOptions& options){
    const auto text=std::holds_alternative<NilString>(input) ? std::u16string_view{} : std::u16string_view(string_text(input));
    std::size_t cursor=0,work=0;
    const auto step=[&]{
        if(work++>=options.instruction_limit)throw runtime_error(RuntimeError::instruction_limit,at);
        if((work&255U)==1 && options.cancelled && options.cancelled())throw runtime_error(RuntimeError::cancelled,at);
    };
    const auto missing=[&]{throw Error("E_ARGUMENT",at,"Expected exactly two numeric coordinates separated by whitespace or a comma",
        "Ожидаются ровно две числовые координаты, разделённые пробелом или запятой");};
    while(cursor<text.size() && stdlib::unicode_whitespace(text[cursor])){step();++cursor;}
    const NumberFormatSettings invariant;
    std::array<double,2> result{};
    for(auto& coordinate:result){
        step();const auto start=cursor;
        while(cursor<text.size() && text[cursor]!=u',' && !stdlib::unicode_whitespace(text[cursor])){step();++cursor;}
        const auto end=cursor;if(end==start)missing();
        bool comma=false;
        while(cursor<text.size()){
            if(stdlib::unicode_whitespace(text[cursor])){step();++cursor;continue;}
            if(text[cursor]!=u',')break;
            if(comma)missing();comma=true;step();++cursor;
        }
        if(comma && cursor==text.size())missing();
        coordinate=std::get<double>(parse_framework_float(Type::real,std::u16string(text.substr(start,end-start)),invariant,at));
        if(coordinate==0)coordinate=0.0;
    }
    if(cursor!=text.size())missing();
    return result;
}
}
