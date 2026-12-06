#pragma once
#include "abc/core.hpp"

namespace abc {
inline bool object_user_interface_payload(const std::vector<TypeInfo>& types,Type type){
    if(!compound(type) || static_cast<unsigned>(type)-64U>=types.size())return false;
    const auto kind=types[static_cast<unsigned>(type)-64U].kind;
    return kind==CompoundKind::user_interface || kind==CompoundKind::collection_interface || kind==CompoundKind::list_interface;
}
// These native CLR reference families retain their identity in Object slots.
// Primitive/string arrays retain the serialization predicate; Object[] is a
// reference payload independently of the narrower serialization format.
inline bool collections_reference_kind(CompoundKind kind){
    return endpoint_collection(kind) || buffer_collection(kind) || node_kind(kind)
        || kind==CompoundKind::association || kind==CompoundKind::linked_list;
}
inline bool native_object_reference_payload(const std::vector<TypeInfo>& types,Type type){
    if(!compound(type) || static_cast<unsigned>(type)-64U>=types.size())return false;
    if(collections_reference_kind(types[static_cast<unsigned>(type)-64U].kind))return true;
    switch(types[static_cast<unsigned>(type)-64U].kind){
    case CompoundKind::array:{
        const auto& shape=types[static_cast<unsigned>(type)-64U];
        return shape.rank==1 && compound(shape.element) && static_cast<unsigned>(shape.element)-64U<types.size()
            && types[static_cast<unsigned>(shape.element)-64U].kind==CompoundKind::boxed_object;
    }
    case CompoundKind::list:case CompoundKind::tuple:case CompoundKind::string_builder:case CompoundKind::callable:
    case CompoundKind::hash_set:case CompoundKind::sorted_set:
    case CompoundKind::dictionary:case CompoundKind::sorted_dictionary:case CompoundKind::sorted_list:return true;
    default:return false;
    }
}
inline bool native_object_payload(const std::vector<TypeInfo>& types,Type type){
    return object_structure_type(types,type) || native_object_reference_payload(types,type);
}
}
