#pragma once
#include "abc/core.hpp"
#include "object_payload.hpp"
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
#if defined(_MSC_VER)
__declspec(noinline)
#elif defined(__GNUC__)
__attribute__((noinline))
#endif
inline bool supported_record_base_fields(const std::vector<TypeInfo>& types,const TypeInfo& shape){
    if(shape.kind!=CompoundKind::record || shape.native_record!=NativeRecord::none)return false;
    // Types have already passed the closed-type verifier. Visit each nested
    // record once so shared type subgraphs cannot cause exponential work.
    std::size_t root=types.size();
    for(std::size_t i=0;i<types.size();++i)if(&types[i]==&shape){root=i;break;}
    if(root==types.size())return false;
    std::vector<std::pair<std::size_t,std::size_t>> pending{{root,0}};
    std::vector<unsigned char> state(types.size());state[root]=1;
    while(!pending.empty()){
        auto& [owner,next]=pending.back();const auto& current=types[owner];
        if(next==current.fields.size()){state[owner]=2;pending.pop_back();continue;}
        const auto& field=current.fields[next++];
            if(primitive_record_field_size(types,field.type) || string_type(field.type)
                || field.type==Type::big_integer || field.type==Type::type_descriptor)continue;
            if(!compound(field.type) || static_cast<unsigned>(field.type)-64U>=types.size())return false;
            const auto index=static_cast<unsigned>(field.type)-64U;const auto& child=types[index];
            if(child.kind==CompoundKind::record && child.native_record==NativeRecord::none){
                if(state[index]==1)return false;
                if(!state[index]){state[index]=1;pending.push_back({index,0});}continue;
            }
            if(child.kind==CompoundKind::object_class || child.kind==CompoundKind::boxed_object
                || child.kind==CompoundKind::array || native_object_reference_payload(types,field.type))continue;
            return false;
    }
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
