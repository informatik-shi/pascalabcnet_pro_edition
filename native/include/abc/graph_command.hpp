#pragma once

#include <cstdint>
#include <span>
#include <string_view>

namespace abc {

struct GraphPoint { double x=0, y=0; };

// Coordinates and image paths are supplied by the executing Pascal program.
// The GUI host consumes the text and vertices during the callback.
struct GraphCommand {
    enum class Kind { line, rectangle, ellipse, clear, resize, caption, save, close, turtle, arc, sector, polyline, polygon, image };
    Kind kind;
    double x=0, y=0, a=0, b=0;
    std::uint32_t argb=0xff000000;
    std::u16string_view text{};
    bool stroke=true, fill=false;
    std::uint32_t stroke_argb=0xff000000, fill_argb=0xffffffff;
    double width=1;
    bool round_cap=false;
    bool visible=false;
    bool scaled=false;
    double start_angle=0, sweep_angle=0;
    std::span<const GraphPoint> vertices{};
};

} // namespace abc
