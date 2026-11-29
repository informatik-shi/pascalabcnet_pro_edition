#pragma once
#include "abc/core.hpp"

namespace abc {
inline constexpr std::string_view nongeneric_comparable_name="$system.icomparable";
inline bool nongeneric_comparable_type(const TypeInfo& type){
    return type.kind==CompoundKind::user_interface && type.name==nongeneric_comparable_name;
}
}
