#pragma once
#include "abc/core.hpp"

namespace abc {
inline constexpr std::string_view optional_attribute_name="$system.runtime.interopservices.optionalattribute";
TypeInfo optional_attribute_class(Type parent);
bool optional_attribute_shape(const std::vector<TypeInfo>& types,const TypeInfo& shape);
}
