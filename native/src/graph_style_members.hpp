#pragma once

#include "abc/core.hpp"

namespace abc {

struct GraphStyleMember {
    std::string_view owner;
    std::string_view name;
    std::string_view getter;
    std::string_view setter;
    Type storage;
    bool color=false;
};

inline constexpr GraphStyleMember graph_style_members[]{
    {"window","width","$graph_canvas_width","$graph_set_canvas_width",Type::real},
    {"window","height","$graph_canvas_height","$graph_set_canvas_height",Type::real},
    {"window","caption","$graph_canvas_caption","$graph_caption",Type::string},
    {"pen","x","$graph_pen_x","",Type::real},
    {"pen","y","$graph_pen_y","",Type::real},
    {"pen","width","$graph_pen_width","$graph_set_pen_width",Type::real},
    {"pen","roundcap","$graph_round_cap","$graph_set_round_cap",Type::boolean},
    {"pen","color","$graph_pen_color","$graph_set_pen_color",Type::int64,true},
    {"brush","color","$graph_brush_color","$graph_set_brush_color",Type::int64,true},
    {"font","name","$graph_font_name","$graph_set_font_name",Type::string},
    {"font","size","$graph_font_size","$graph_set_font_size",Type::real},
    {"font","color","$graph_font_color","$graph_set_font_color",Type::int64,true},
    {"font","style","","$graph_set_font_style",Type::integer},
};

struct GraphPenMotion {
    std::string_view name;
    std::int32_t mode;
};

inline constexpr GraphPenMotion graph_pen_motions[]{
    {"moveto",0},
    {"moveby",1},
    {"moverel",1},
    {"moveon",1},
    {"lineto",2},
    {"lineby",3},
    {"linerel",3},
    {"lineon",3},
};

} // namespace abc
