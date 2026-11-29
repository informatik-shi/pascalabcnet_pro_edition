#pragma once
#include "abc/core.hpp"
#include <span>

namespace abc {
struct Values;
constexpr bool is_mixed_array_concat(CompoundMethod method) {
    return method>=CompoundMethod::array_concat_byte_integer
        && method<=CompoundMethod::array_concat_integer_uint64;
}
std::optional<CompoundMethod> mixed_array_concat_method(Type left,Type right);
Type mixed_array_concat_element(CompoundMethod method);
std::vector<Type> mixed_array_concat_parameters(const std::vector<TypeInfo>& types,CompoundMethod method);
bool mixed_array_concat_signature(const Program& program,Type owner,CompoundMethod method);
Value mixed_array_concat_invoke(Values& values,Type owner,CompoundMethod method,
    std::span<const Value> arguments,const ExecutionOptions& options);
}
