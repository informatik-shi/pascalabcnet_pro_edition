#pragma once

#include "abc/core.hpp"
#include "graph_state.hpp"
#include <span>

namespace abc {

Value invoke_graph_command(std::string_view,std::span<const Value>,const ExecutionOptions&,GraphState&,SourceLocation);

} // namespace abc
