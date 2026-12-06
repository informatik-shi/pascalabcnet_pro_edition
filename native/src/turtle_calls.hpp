#pragma once

#include "abc/core.hpp"
#include <array>

namespace abc {

struct TurtleCall {
    std::string_view name;
    std::string_view builtin;
    std::array<Type,2> parameters{};
    std::size_t count=0;
};

inline constexpr TurtleCall turtle_calls[]{
    {"forw","$turtle_forward",{Type::real},1},
    {"back","$turtle_back",{Type::real},1},
    {"turn","$turtle_turn",{Type::real},1},
    {"turnright","$turtle_turn",{Type::real},1},
    {"turnleft","$turtle_left",{Type::real},1},
    {"hide","$turtle_hide"},
    {"show","$turtle_show"},
    {"down","$turtle_down"},
    {"up","$turtle_up"},
    {"setwidth","$graph_set_pen_width",{Type::real},1},
    {"setcolor","$graph_set_pen_color",{Type::int64},1},
    {"moveto","$turtle_move",{Type::real,Type::real},2},
    {"save","$graph_save",{Type::string},1},
};

} // namespace abc
