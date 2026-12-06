#pragma once

#include "abc/core.hpp"
#include <span>

namespace abc {

// Returns true when the source program requested Window.Close.
bool submit_graph_command(std::string_view,std::span<const Value>,const ExecutionOptions&,SourceLocation);

} // namespace abc
