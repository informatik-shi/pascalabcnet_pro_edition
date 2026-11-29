#pragma once
#include "abc/core.hpp"

namespace abc {
bool contains_reference_types(const Program&,ReflectedType,SourceLocation,const ExecutionOptions&);
}
