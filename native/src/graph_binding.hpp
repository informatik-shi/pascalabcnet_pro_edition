#pragma once

#include "hir.hpp"
#include <array>

namespace abc {

struct GraphShape {
    std::string_view primitive;
    std::int32_t flags;
    bool circle=false;
};

inline std::optional<GraphShape> graph_shape(std::string_view name){
    if(name=="line")return GraphShape{"$graph_line",1};
    struct ShapeFamily {
        std::string_view name,outline,fill,primitive;
        bool circle;
    };
    constexpr ShapeFamily families[]{
        {"rectangle","drawrectangle","fillrectangle","$graph_rectangle",false},
        {"ellipse","drawellipse","fillellipse","$graph_ellipse",false},
        {"circle","drawcircle","fillcircle","$graph_ellipse",true},
    };
    for(const auto& family:families){
        if(name==family.name)return GraphShape{family.primitive,3,family.circle};
        if(name==family.outline)return GraphShape{family.primitive,1,family.circle};
        if(name==family.fill)return GraphShape{family.primitive,2,family.circle};
    }
    return {};
}

std::optional<std::uint32_t> graph_named_color(std::string_view name);
std::size_t add_graph_color_factory(hir::Module&,Type,SourceLocation);
std::size_t add_graph_color_packer(hir::Module&,Type,SourceLocation);

} // namespace abc
