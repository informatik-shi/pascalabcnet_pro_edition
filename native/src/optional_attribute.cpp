#include "optional_attribute.hpp"
#include "countries.hpp"

namespace abc {
TypeInfo optional_attribute_class(Type parent) {
    TypeInfo result{std::string(optional_attribute_name),CompoundKind::object_class,Type::invalid,{}};
    result.key=parent;
    result.display_name="System.Runtime.InteropServices.OptionalAttribute";
    return result;
}
bool optional_attribute_shape(const std::vector<TypeInfo>& types,const TypeInfo& shape) {
    if(shape.name!=optional_attribute_name || shape.kind!=CompoundKind::object_class
        || shape.element!=Type::invalid || shape.abstract_class || !shape.fields.empty()
        || shape.display_name!="System.Runtime.InteropServices.OptionalAttribute"
        || !compound(shape.key) || static_cast<unsigned>(shape.key)-64U>=types.size())return false;
    const auto& parent=types[static_cast<unsigned>(shape.key)-64U];
    return parent.name==system_attribute_name && countries_class_shape(types,parent);
}
}
