#pragma once

#include <cstdint>

namespace abc {

// Each Pascal execution owns its pen position and drawing style.
struct GraphState {
    double x=0;
    double y=0;
    double width=1;
    std::uint32_t pen=0xff000000;
    std::uint32_t brush=0xffffffff;
    bool round_cap=false;
};

} // namespace abc
