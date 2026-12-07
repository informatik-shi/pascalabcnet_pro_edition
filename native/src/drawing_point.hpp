#pragma once
#include "abc/core.hpp"
namespace abc {
namespace hir {struct Module;}
inline bool drawing_point_type(const TypeInfo& shape){
    return shape.kind==CompoundKind::record && shape.name=="$drawing_point" && shape.fields.size()==2
        && shape.fields[0].type==Type::integer && shape.fields[1].type==Type::integer;
}
std::uint32_t drawing_point_hash(const Aggregate&);
struct NumberFormatSettings;
std::u16string drawing_point_text(const Aggregate&,const NumberFormatSettings&,SourceLocation);
struct DrawingPointBinding {
    std::size_t factory,packed_factory;
    std::vector<std::pair<std::string,std::size_t>> methods;
    std::vector<PropertyMetadata> properties;
};
DrawingPointBinding make_drawing_point_binding(hir::Module&,Type,SourceLocation);
std::size_t add_drawing_point_tuple_conversion(hir::Module&,Type from,Type to,bool from_point,SourceLocation);
std::size_t add_drawing_point_scale(hir::Module&,Type,SourceLocation);
}
