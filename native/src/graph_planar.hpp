#pragma once
#include "abc/core.hpp"
#include <bit>
#include <array>

namespace abc {
struct NumberFormatSettings;
std::array<double,2> parse_graph_planar(const Value&,SourceLocation,const ExecutionOptions&);
std::u16string graph_planar_text(const Aggregate&,const NumberFormatSettings&,SourceLocation);
inline bool graph_planar_record(const TypeInfo& shape){
    return shape.kind==CompoundKind::record && shape.native_record==NativeRecord::none
        && (shape.name=="$graphwpf_point" || shape.name=="$graphwpf_vector")
        && shape.fields.size()==2 && shape.fields[0].name=="x" && shape.fields[1].name=="y"
        && shape.fields[0].type==Type::real && shape.fields[1].type==Type::real;
}
inline std::uint32_t graph_planar_hash(const Aggregate& value){
    const auto hash=[](double coordinate){
        if(coordinate==0)return std::uint32_t{0};
        const auto bits=std::bit_cast<std::uint64_t>(coordinate);
        return static_cast<std::uint32_t>(bits)^static_cast<std::uint32_t>(bits>>32U);
    };
    return hash(std::get<double>(value.items[0]->value))^hash(std::get<double>(value.items[1]->value));
}
}
