#pragma once
#include "abc/core.hpp"
#include <span>
namespace abc {
Value replace_framework_string(std::span<const Value>,SourceLocation,const ExecutionOptions&);
}
