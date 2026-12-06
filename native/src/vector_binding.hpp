#pragma once
#include "hir.hpp"
#include <map>
namespace abc {
inline constexpr std::string_view vector_class_name="$linearalgebraml_vector";
struct ClassLibraryBinding {
    Type owner=Type::invalid;
    std::vector<std::size_t> constructors;
    std::map<std::string,std::size_t> methods;
    std::map<std::string,std::size_t> static_methods;
    std::map<std::string,std::vector<std::size_t>> additional_overloads;
    std::map<std::string,std::vector<std::size_t>> operators;
    std::map<Type,std::size_t> conversions;
    std::vector<PropertyMetadata> properties,static_properties;
};
using VectorBinding=ClassLibraryBinding;
struct VectorLibraryTypes {Type transform,predicate,indexed_predicate,indices,values_sequence;};
VectorBinding make_vector_binding(hir::Module&,Type owner,Type reals,Type integers,Type builder,VectorLibraryTypes,SourceLocation);
std::map<std::string,std::size_t> make_ml_vector_binding(hir::Module&,Type owner,Type reals,Type integers,
    std::size_t integer_constructor,std::size_t clone,SourceLocation);
}
