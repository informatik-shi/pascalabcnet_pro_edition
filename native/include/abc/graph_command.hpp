#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace abc {

struct GraphPoint { double x=0, y=0; };
struct GraphVector3 { double x=0, y=0, z=0; };

struct GraphCamera {
    GraphVector3 position{2.29623663578437,18.3698930862749,22.9623663578437};
    GraphVector3 look_direction{-2.29623663578437,-18.3698930862749,-22.9623663578437};
    GraphVector3 up_direction{0,0,1};
    double field_of_view=45;
};

struct GraphEllipsoid3D {
    GraphVector3 center,radii;
    std::uint32_t argb=0xff000000;
};

struct GraphBox3D {
    GraphVector3 center,size;
    std::uint32_t argb=0xff000000;
};

struct GraphConeProfile {
    double height=0,base_radius=0,top_radius=0;
    bool top_cap=true;
};
enum class GraphConeMeasure { height,base_radius,top_radius,radius };

struct GraphRotation {
    double w=1,x=0,y=0,z=0;
};

struct GraphSolid3D {
    enum class Kind { box, ellipsoid, truncated_cone, triangle };
    Kind kind=Kind::box;
    GraphVector3 center,dimensions;
    std::uint32_t argb=0xff000000;
    bool visible=true;
    GraphConeProfile cone;
    GraphRotation rotation;
    double uniform_scale=1;
    // Translation produced by rotation around local pivots, before scaling.
    GraphVector3 pivot_offset;
    std::array<GraphVector3,3> triangle{};
};

enum class GraphMarker { none, circle, box, triangle, diamond, cross };
enum class GraphFontStyle { normal,bold,italic,bold_italic };
enum class GraphTextAlignment { left_top,center_top,right_top,left_center,center,right_center,
    left_bottom,center_bottom,right_bottom };
enum class GraphSurface { wpf, abc };

struct GraphCoordinateTransform {
    double origin_x=0, origin_y=0, scale=1;
    bool mathematical=false;
};

// Coordinates and image paths are supplied by the executing Pascal program.
// The GUI host consumes the text, vertices and pixels during the callback.
struct GraphCommand {
    enum class Kind { line, rectangle, rounded_rectangle, ellipse, flood_fill, clear, resize, caption, save, close, turtle, arc, sector, polyline, polygon, image,
        camera_3d, background_3d, box_3d, ellipsoid_3d, hide_guides_3d, save_3d, update_solid_3d,
        plot_create, plot_title, plot_range, plot_line, plot_markers, plot_change, plot_color, plot_thickness, plot_marker,
        plot_grid_create, plot_grid_resize, truncated_cone_3d, triangle_3d, text_out, coordinates, pixels, pixel_cells, canvas_init, read_pixel,
        curve, closed_curve, lock_drawing, unlock_drawing, redraw, full_redraw, center_window, process_events };
    Kind kind;
    double x=0, y=0, a=0, b=0;
    std::uint32_t argb=0xff000000;
    std::u16string_view text{};
    bool stroke=true, fill=false;
    std::uint32_t stroke_argb=0xff000000, fill_argb=0xffffffff;
    double width=1;
    bool round_cap=false;
    bool antialias=false;
    bool visible=false;
    bool scaled=false;
    double start_angle=0, sweep_angle=0;
    double corner_width=0, corner_height=0;
    std::span<const GraphPoint> vertices{};
    std::span<const std::uint32_t> pixels{};
    GraphCoordinateTransform coordinates;
    GraphCamera camera;
    GraphBox3D box;
    GraphEllipsoid3D ellipsoid;
    // The ordinal of the solid in its scene, starting with the first add command.
    std::size_t solid_index=0;
    GraphSolid3D solid;
    std::size_t chart_index=0;
    GraphMarker marker=GraphMarker::none;
    double marker_size=0;
    std::size_t series_index=0;
    std::optional<std::size_t> plot_grid;
    int grid_rows=1,grid_columns=1;
    double grid_margin=0;
    std::u16string_view font_family{};
    double font_size=14;
    GraphFontStyle font_style=GraphFontStyle::normal;
    GraphTextAlignment text_alignment=GraphTextAlignment::left_top;
    GraphSurface surface=GraphSurface::wpf;
};

} // namespace abc
