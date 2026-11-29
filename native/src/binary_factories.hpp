#pragma once
#include "binary_file.hpp"

namespace abc {
// Static constructor calls share the binary resource's checked method space.
// Keep their tags separate from the instance operations/state header.
enum class BinaryFactoryMethod : std::uint8_t {
    open=static_cast<unsigned>(BinaryMethod::set_element_type)+1,
    create,open_encoding,create_encoding
};
inline bool binary_factory_method(BinaryMethod method){
    const auto tag=static_cast<unsigned>(method);
    return tag>=static_cast<unsigned>(BinaryFactoryMethod::open) && tag<=static_cast<unsigned>(BinaryFactoryMethod::create_encoding);
}
inline bool binary_factory_encoding(BinaryMethod method){
    const auto tag=static_cast<unsigned>(method);
    return tag==static_cast<unsigned>(BinaryFactoryMethod::open_encoding) || tag==static_cast<unsigned>(BinaryFactoryMethod::create_encoding);
}
inline bool binary_factory_creates(BinaryMethod method){
    const auto tag=static_cast<unsigned>(method);
    return tag==static_cast<unsigned>(BinaryFactoryMethod::create) || tag==static_cast<unsigned>(BinaryFactoryMethod::create_encoding);
}
}
