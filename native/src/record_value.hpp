#pragma once
#include "abc/core.hpp"
#include <algorithm>

namespace abc {
inline std::size_t primitive_record_field_size(const std::vector<TypeInfo>& types,Type field){
    switch(field){
    case Type::shortint:case Type::byte:case Type::boolean:return 1;
    case Type::smallint:case Type::word:case Type::character:return 2;
    case Type::integer:case Type::longword:case Type::single:return 4;
    case Type::int64:case Type::uint64:case Type::real:return 8;
    default:
        return compound(field) && static_cast<unsigned>(field)-64U<types.size()
            && types[static_cast<unsigned>(field)-64U].kind==CompoundKind::enumeration ? 4 : 0;
    }
}
inline bool primitive_record_fields(const std::vector<TypeInfo>& types,const TypeInfo& shape){
    if(shape.kind!=CompoundKind::record || shape.native_record!=NativeRecord::none)return false;
    for(const auto& field:shape.fields)if(!primitive_record_field_size(types,field.type))return false;
    return true;
}
// CLR sequential primitive records compare their bits only when no padding is
// required. Padding switches ValueType.Equals to each field's value equality.
inline bool bitwise_primitive_record(const std::vector<TypeInfo>& types,const TypeInfo& shape){
    if(!primitive_record_fields(types,shape) || shape.fields.empty())return false;
    std::size_t offset=0,payload=0,alignment=1;
    for(const auto& field:shape.fields){
        const auto width=primitive_record_field_size(types,field.type);
        alignment=std::max(alignment,width);payload+=width;
        offset=(offset+width-1)/width*width+width;
    }
    return (offset+alignment-1)/alignment*alignment==payload;
}
}
