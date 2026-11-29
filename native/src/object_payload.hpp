#pragma once
#include "abc/core.hpp"

namespace abc {
// These native CLR reference families retain their identity in Object slots.
// Keep value-record and array admission in the existing shared predicates.
inline bool native_object_reference_payload(const std::vector<TypeInfo>& types,Type type){
    if(!compound(type) || static_cast<unsigned>(type)-64U>=types.size())return false;
    switch(types[static_cast<unsigned>(type)-64U].kind){
    case CompoundKind::list:case CompoundKind::tuple:case CompoundKind::string_builder:return true;
    default:return false;
    }
}
inline bool native_object_payload(const std::vector<TypeInfo>& types,Type type){
    return object_structure_type(types,type) || native_object_reference_payload(types,type);
}
}
