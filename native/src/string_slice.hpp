#pragma once
#include "abc/core.hpp"
#include <span>

namespace abc {
Value string_slice(std::span<const Value> arguments,SourceLocation location,const ExecutionOptions& options);
}
