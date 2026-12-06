#pragma once

#include <cstdint>

namespace abc {

struct TurtleState {
    double x=400;
    double y=300;
    double angle=-90;
    bool drawing=false;
    bool visible=true;
};

// Each Pascal execution owns its pen position and drawing style.
struct GraphState {
    double x=0;
    double y=0;
    double width=1;
    std::uint32_t pen=0xff000000;
    std::uint32_t brush=0xffffffff;
    bool round_cap=false;
    TurtleState turtle;
};

} // namespace abc
