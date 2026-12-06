#pragma once

#include "abc/core.hpp"
#include "graph_state.hpp"
#include <span>

namespace abc {

struct Values;
void invoke_graph_path(Values&,std::span<const Value>,const ExecutionOptions&,const GraphState&);
void invoke_graph_pixels(Values&,std::span<const Value>,const ExecutionOptions&);
Value invoke_plot_series(Values&,std::span<const Value>,const ExecutionOptions&,GraphState&,ArrayOperation);
Value invoke_graph_command(std::string_view,std::span<const Value>,const ExecutionOptions&,GraphState&,SourceLocation);

} // namespace abc
