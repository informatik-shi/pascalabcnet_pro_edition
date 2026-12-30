#pragma once
#include "abc/graph_command.hpp"
#include <string_view>

namespace abc {
struct GraphABCPath {
    std::string_view name;
    GraphCommand::Kind kind;
    bool stroke,fill;
};

inline constexpr GraphABCPath graphabc_paths[]{
    {"polyline",GraphCommand::Kind::polyline,true,false},
    {"drawpolygon",GraphCommand::Kind::polygon,true,false},
    {"fillpolygon",GraphCommand::Kind::polygon,false,true},
    {"polygon",GraphCommand::Kind::polygon,true,true},
    {"curve",GraphCommand::Kind::curve,true,false},
    {"drawclosedcurve",GraphCommand::Kind::closed_curve,true,false},
    {"fillclosedcurve",GraphCommand::Kind::closed_curve,false,true},
    {"closedcurve",GraphCommand::Kind::closed_curve,true,true},
};
}
