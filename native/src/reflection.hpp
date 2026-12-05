#pragma once

#include "abc/core.hpp"
#include <span>

namespace abc {
struct Values;
inline constexpr std::string_view property_info_class_name="$system.reflection.propertyinfo";
inline constexpr std::string_view member_info_class_name="$system.reflection.memberinfo";
inline constexpr std::string_view parameter_info_class_name="$system.reflection.parameterinfo";
inline constexpr std::string_view parameter_attributes_type_name="system.reflection.parameterattributes";
inline constexpr std::string_view member_types_type_name="system.reflection.membertypes";
inline constexpr std::string_view property_attributes_type_name="system.reflection.propertyattributes";
inline bool native_reflection_enum(std::string_view name) {
    return name==parameter_attributes_type_name || name==member_types_type_name || name==property_attributes_type_name;
}
inline constexpr std::uint32_t property_info_runtime_implementation=22,parameter_info_runtime_implementation=23;
enum class ReflectionMethod {
    get_property, get_property_typed, get_property_indices, get_property_typed_indices, get_properties, name, property_type, declaring_type, reflected_type,
    can_read, can_write, get_value, get_value_indexed, attributes, attributes_typed,
    is_defined, to_string, base_type, set_value, set_value_indexed, get_index_parameters, parameter_type, parameter_position, parameter_member,
    parameter_in, parameter_out, parameter_optional, parameter_has_default, parameter_default, parameter_raw_default,
    parameter_attributes, parameter_retval,
    member_type, property_attributes, property_special,
    attribute_equals, attribute_hash, attribute_default, attribute_type_id,
    type_is_array, type_is_pointer, type_has_element, type_element, type_array_rank,
    type_is_value, type_is_class, type_is_interface, type_is_primitive, type_is_enum,
    metadata_equals, metadata_hash, object_equals, object_hash, class_default_equals, class_default_hash,
    type_is_generic, type_generic_arguments, count
};
struct ReflectionSignature { std::vector<Type> parameters;Type result; };
TypeInfo member_info_class();
bool member_info_shape(const TypeInfo& shape);
TypeInfo property_info_class(Type parent);
bool property_info_shape(const std::vector<TypeInfo>& types,const TypeInfo& shape);
TypeInfo parameter_info_class();
bool parameter_info_shape(const TypeInfo& shape);
TypeInfo reflection_enum_type(std::string_view name);
bool reflection_enum_shape(const TypeInfo& shape);
void verify_property_metadata(const Program& program);
bool parameter_default_valid(const Program& program,const Parameter& parameter);
std::optional<ReflectionSignature> reflection_signature(const std::vector<TypeInfo>& types,Type owner,ReflectionMethod method);
Value reflection_invoke(Values& values,Type owner,ReflectionMethod method,std::span<const Value> arguments,const ExecutionOptions& options);
}
