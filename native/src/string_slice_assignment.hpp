#pragma once
#include "abc/core.hpp"
#include <span>

namespace abc {
std::optional<Value> string_slice_assignment(std::span<const Value>,SourceLocation,const ExecutionOptions&,
    const std::shared_ptr<Cell>& target = {});
}
