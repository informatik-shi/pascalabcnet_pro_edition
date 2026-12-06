#pragma once

#include "abc/core.hpp"
#include "graph_state.hpp"
#include <span>

namespace abc {

struct Values;
void invoke_graph_path(Values&,std::span<const Value>,const ExecutionOptions&,const GraphState&);
Value invoke_plot_line(Values&,std::span<const Value>,const ExecutionOptions&,GraphState&);
Value invoke_graph_command(std::string_view,std::span<const Value>,const ExecutionOptions&,GraphState&,SourceLocation);

} // namespace abc
