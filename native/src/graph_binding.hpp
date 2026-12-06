#pragma once

#include "hir.hpp"
#include <array>

namespace abc {

struct GraphShape {
    std::string_view primitive;
    std::int32_t flags;
    bool circle=false;
    bool angular=false;
};

inline std::optional<GraphShape> graph_shape(std::string_view name){
    if(name=="line")return GraphShape{"$graph_line",1};
    if(name=="arrow")return GraphShape{"$graph_arrow",1};
    if(name=="arc")return GraphShape{"$graph_arc",1,false,true};
    if(name=="sector" || name=="pie")return GraphShape{"$graph_sector",3,false,true};
    if(name=="drawsector")return GraphShape{"$graph_sector",1,false,true};
    if(name=="fillsector")return GraphShape{"$graph_sector",2,false,true};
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

inline std::optional<std::int32_t> graph_path_flags(std::string_view name){
    if(name=="polyline" || name=="lines")return 1;
    if(name=="polygon")return 1|2|8;
    if(name=="drawpolygon")return 1|8;
    if(name=="fillpolygon")return 2|8;
    return {};
}

std::optional<std::uint32_t> graph_named_color(std::string_view name);
std::size_t add_graph_color_factory(hir::Module&,Type,SourceLocation);
std::size_t add_graph_point_factory(hir::Module&,Type,SourceLocation);
std::size_t add_graph_vector_factory(hir::Module&,Type,SourceLocation);
std::size_t add_graph_point_add_assign(hir::Module&,Type,Type,SourceLocation);
std::size_t add_graph_point_offset(hir::Module&,Type,SourceLocation);
std::array<std::size_t,2> add_graph_vector_mutators(hir::Module&,Type,SourceLocation);
std::size_t add_graph_random_point(hir::Module&,Type,std::size_t,SourceLocation);
std::size_t add_graph_random_points(hir::Module&,Type,Type,std::size_t,SourceLocation);
std::size_t add_graph_spatial_factory(hir::Module&,Type,SourceLocation);
std::size_t add_graph_material_factory(hir::Module&,Type,SourceLocation);
std::size_t add_graph_solid_constructor(hir::Module&,Type,SourceLocation);
struct GraphObjectBinding {
    std::vector<std::pair<std::string,std::size_t>> methods;
    std::vector<PropertyMetadata> properties;
};
GraphObjectBinding make_graph_object_binding(hir::Module&,Type owner,Type point,Type vector,SourceLocation);
GraphObjectBinding make_graph_triangle_binding(hir::Module&,Type owner,Type point,SourceLocation);
PropertyMetadata add_graph_visibility(hir::Module&,Type owner,SourceLocation);
std::vector<PropertyMetadata> make_graph_cone_properties(hir::Module&,Type owner,bool cylinder,SourceLocation);
struct PlotChartBinding {
    std::vector<std::size_t> line_constructors,marker_constructors,line_methods,marker_methods,change_methods;
    std::vector<PropertyMetadata> properties;
};
std::size_t add_plot_rect_factory(hir::Module&,Type,SourceLocation);
std::size_t add_graph_rect_factory(hir::Module&,Type,SourceLocation);
struct PlotLibraryTypes {
    Type base,line,marker,series,rectangle,color,marker_type,reals,real_array,function;
};
PlotChartBinding make_plot_chart_binding(hir::Module&,const PlotLibraryTypes&,
    std::size_t pack_color,SourceLocation);
struct PlotGridBinding {
    std::vector<std::size_t> constructors;
    std::vector<PropertyMetadata> properties;
};
PlotGridBinding make_plot_grid_binding(hir::Module&,Type owner,SourceLocation);
std::size_t add_graph_color_packer(hir::Module&,Type,SourceLocation);

} // namespace abc
