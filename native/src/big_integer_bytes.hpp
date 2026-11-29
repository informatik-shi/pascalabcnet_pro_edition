#pragma once
#include "abc/core.hpp"
#include <span>

namespace abc {
struct Values;
enum class BigIntegerBytesMethod : std::uint8_t { to_bytes, from_bytes };
bool big_integer_bytes_signature(const Program&,std::size_t);
std::vector<Type> big_integer_bytes_parameters(std::size_t);
Type big_integer_bytes_result(std::size_t);
Value big_integer_bytes_invoke(Values&,std::size_t,std::span<const Value>,const ExecutionOptions&);
}
