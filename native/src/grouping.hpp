#pragma once
#include "abc/core.hpp"
namespace abc {
inline constexpr std::string_view grouping_interface_name="$system.linq.igrouping";
inline bool grouping_interface_type(const TypeInfo& type){return type.kind==CompoundKind::user_interface && type.name==grouping_interface_name;}
inline Type grouping_key_type(const TypeInfo& type){const auto& members=type.interfaces.read().members;return members.empty() ? Type::invalid : members[0].result;}
inline Type grouping_element_type(const std::vector<TypeInfo>& types,const TypeInfo& type){
    const auto& parents=type.interfaces.read().parents;if(parents.size()!=1 || !compound(parents[0]))return Type::invalid;
    const auto index=static_cast<unsigned>(parents[0])-64U;if(index>=types.size() || types[index].kind!=CompoundKind::sequence)return Type::invalid;return types[index].element;
}
}
