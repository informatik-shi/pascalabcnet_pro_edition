#pragma once

#include "abc/graph_command.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace abc {

struct TurtleState {
    double x=400;
    double y=300;
    double angle=-90;
    bool drawing=false;
    bool visible=true;
};

struct PlotSeriesState {
    std::uint32_t argb=0;
    GraphMarker marker=GraphMarker::none;
};

struct PlotGridState {
    std::int32_t rows=1,columns=1;
    double margin=5;
};

// Each Pascal execution owns its pen position and drawing style.
struct GraphState {
    double x=0;
    double y=0;
    double width=1;
    double arrow_size_along=8, arrow_size_across=3.2;
    std::uint32_t pen=0xff000000;
    std::uint32_t brush=0xffffffff;
    bool round_cap=false;
    std::u16string font_family=u"Arial";
    double font_size=14;
    std::uint32_t font_color=0xff000000;
    GraphFontStyle font_style=GraphFontStyle::normal;
    TurtleState turtle;
    GraphCoordinateTransform coordinates;
    double standard_pen_width=1;
    double canvas_width=800;
    double canvas_height=600;
    std::u16string caption=u"Графика WPF";
    GraphCamera camera;
    std::uint32_t background_3d=0xffffffff;
    std::vector<GraphSolid3D> solids;
    std::vector<std::vector<PlotSeriesState>> plots;
    std::vector<PlotGridState> plot_grids;
    std::optional<std::size_t> active_plot_grid;
};

} // namespace abc
