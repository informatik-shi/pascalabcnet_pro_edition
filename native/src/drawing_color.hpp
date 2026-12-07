#pragma once
#include "abc/core.hpp"
#include <span>
namespace abc {
inline bool media_color_type(const TypeInfo& shape){
    return shape.kind==CompoundKind::record && shape.name=="$graphwpf_color" && shape.fields.size()==4
        && shape.fields[0].type==Type::byte && shape.fields[1].type==Type::byte
        && shape.fields[2].type==Type::byte && shape.fields[3].type==Type::byte;
}
inline bool drawing_color_type(const TypeInfo& shape){
    return shape.kind==CompoundKind::record && shape.name=="$drawing_color" && shape.fields.size()==6
        && shape.fields[0].type==Type::byte && shape.fields[1].type==Type::byte
        && shape.fields[2].type==Type::byte && shape.fields[3].type==Type::byte
        && shape.fields[4].type==Type::integer && shape.fields[5].type==Type::string;
}
std::uint32_t drawing_color_argb(const Aggregate&);
std::uint32_t drawing_color_hash(const Aggregate&);
Value drawing_color_info(std::span<const Value>,SourceLocation);
std::u16string drawing_color_text(const Aggregate&);
std::u16string media_color_text(const Aggregate&);
struct DrawingNamedColor {std::uint32_t argb;std::u16string_view name;};
std::optional<DrawingNamedColor> drawing_named_color(std::string_view);
std::optional<DrawingNamedColor> drawing_static_color(std::string_view);
}
