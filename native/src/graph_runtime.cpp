#include "graph_runtime.hpp"
#include "graph3d_rotation.hpp"
#include "graph_planar.hpp"
#include "abc/graph_command.hpp"
#include "runtime_values.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <limits>

namespace abc {
namespace {

double finite_coordinate(double value,SourceLocation location){
    if(!std::isfinite(value))
        throw Error("E_RANGE",location,"GraphWPF coordinates must be finite",
            "Координаты GraphWPF должны быть конечными");
    return value;
}

void validate_pen_width(double width,SourceLocation location){
    if(!std::isfinite(width) || width<0)
        throw Error("E_RANGE",location,"GraphWPF pen width must be finite and nonnegative",
            "Ширина пера GraphWPF должна быть конечной и неотрицательной");
}

void set_pen(GraphCommand& command,const GraphState& state,SourceLocation location){
    validate_pen_width(state.width,location);
    command.width=state.width;
    command.stroke_argb=state.pen;
    command.round_cap=state.round_cap;
}

void draw_arrow(const ExecutionOptions& options,const GraphState& state,
    const GraphCommand& shaft,SourceLocation location){
    const auto dx=finite_coordinate(shaft.a-shaft.x,location);
    const auto dy=finite_coordinate(shaft.b-shaft.y,location);
    const auto length=finite_coordinate(std::hypot(dx,dy),location);
    if(length==0)return;
    const auto ux=dx/length,uy=dy/length;
    const auto along=finite_coordinate(state.arrow_size_along/state.coordinates.scale,location);
    const auto across=finite_coordinate(state.arrow_size_across/state.coordinates.scale,location);
    const auto back_x=shaft.a-ux*along,back_y=shaft.b-uy*along;
    const auto side_x=uy*across,side_y=-ux*across;
    const std::array<GraphPoint,3> points{{
        {shaft.a,shaft.b},
        {finite_coordinate(back_x+side_x,location),finite_coordinate(back_y+side_y,location)},
        {finite_coordinate(back_x-side_x,location),finite_coordinate(back_y-side_y,location)}
    }};
    auto head=shaft;
    head.kind=GraphCommand::Kind::polygon;
    head.vertices=points;
    head.fill=true;
    // In GraphWPF the fill is black even when the stroke uses an explicit color.
    head.argb=head.fill_argb=0xff000000;
    options.graph(shaft,location);
    options.graph(head,location);
}

void require_graph_host(const ExecutionOptions& options,SourceLocation location){
    if(!options.graph)
        throw Error("E_UI",location,"GraphWPF drawing requires the Qt runner",
            "Для рисования GraphWPF нужен запуск через Qt");
}

void set_shape_style(GraphCommand& command,const GraphState& state,std::uint32_t argb,
    std::int32_t flags,SourceLocation location){
    const auto explicit_color=(flags&4)!=0;
    command.stroke=(flags&1)!=0;
    command.fill=(flags&2)!=0;
    if(command.stroke)set_pen(command,state,location);
    if(command.stroke && !command.fill && explicit_color){
        command.stroke_argb=argb;
        command.round_cap=false;
    }
    command.fill_argb=explicit_color ? argb : state.brush;
    command.argb=command.fill ? command.fill_argb : command.stroke_argb;
}

void resize_graph_window(const ExecutionOptions& options,GraphState& state,double width,double height,SourceLocation location){
    GraphCommand command{GraphCommand::Kind::resize};
    command.x=width;
    command.y=height;
    options.graph(command,location);
    state.canvas_width=width;
    state.canvas_height=height;
}

struct GraphCoordinateBounds {
    double xmin, xmax, ymin, ymax;
};

GraphCoordinateBounds coordinate_bounds(const GraphCoordinateTransform& transform,const GraphState& state) {
    const auto x=transform.origin_x,y=transform.origin_y,scale=transform.scale;
    return {-x/scale,(state.canvas_width-x)/scale,(y-state.canvas_height)/scale,y/scale};
}

void validate_coordinate_grid(const GraphCoordinateBounds& bounds,SourceLocation location) {
    const auto [xmin,xmax,ymin,ymax]=bounds;
    const auto xfrom=std::nearbyint(xmin),xto=std::nearbyint(xmax);
    const auto yfrom=std::nearbyint(ymin),yto=std::nearbyint(ymax);
    if(!std::isfinite(xto-xfrom) || !std::isfinite(yto-yfrom) ||
        xto-xfrom+yto-yfrom>10000 ||
        std::max({std::abs(xfrom),std::abs(xto),std::abs(yfrom),std::abs(yto)})>=0x1p53)
        throw Error("E_LIMIT",location,"GraphWPF coordinate grid is too large",
            "Координатная сетка GraphWPF слишком велика");
}

void draw_coordinate_grid(const ExecutionOptions& options,const GraphState& state,SourceLocation location) {
    const auto [xmin,xmax,ymin,ymax]=coordinate_bounds(state.coordinates,state);
    GraphCommand line{GraphCommand::Kind::line};
    set_pen(line,state,location);
    const auto draw=[&](double x1,double y1,double x2,double y2){
        line.x=x1; line.y=y1; line.a=x2; line.b=y2;
        options.graph(line,location);
    };
    line.argb=line.stroke_argb=0xffd3d3d3;
    line.round_cap=false;
    for(double y=std::nearbyint(ymin);y<=std::nearbyint(ymax);++y)draw(xmin,y,xmax,y);
    for(double x=std::nearbyint(xmin);x<=std::nearbyint(xmax);++x)draw(x,ymin,x,ymax);
    line.argb=line.stroke_argb=state.pen;
    line.round_cap=state.round_cap;
    draw(xmin,0,xmax,0);
    draw(0,ymin,0,ymax);
}

void set_graph_coordinates(std::string_view name,std::span<const Value> arguments,
    const ExecutionOptions& options,GraphState& state,SourceLocation location) {
    const auto coordinate=[&](std::size_t index){
        return finite_coordinate(std::get<double>(arguments[index]),location);
    };
    GraphCoordinateTransform transform;
    transform.mathematical=name=="$graph_math_coords";
    const auto standard_width=state.coordinates.mathematical ? state.standard_pen_width : state.width;
    double width=standard_width;
    bool grid=false;
    if(transform.mathematical){
        const auto xmin=coordinate(0),xmax=coordinate(1);
        if(xmax<=xmin)
            throw Error("E_RANGE",location,"GraphWPF XMax must exceed XMin",
                "XMax должен быть больше XMin в GraphWPF");
        transform.scale=state.canvas_width/finite_coordinate(xmax-xmin,location);
        transform.origin_x=-xmin*transform.scale;
        transform.origin_y=std::get<bool>(arguments[3])
            ? state.canvas_height+coordinate(2)*transform.scale : state.canvas_height/2;
        width=standard_width/transform.scale;
        grid=std::get<bool>(arguments[4]);
    }else{
        transform.scale=coordinate(0);
        transform.origin_x=coordinate(1);
        transform.origin_y=coordinate(2);
    }
    if(!std::isfinite(transform.scale) || transform.scale==0 || !std::isfinite(1/transform.scale))
        throw Error("E_RANGE",location,"GraphWPF coordinate scale must be finite and nonzero",
            "Масштаб координат GraphWPF должен быть конечным и ненулевым");
    finite_coordinate(transform.origin_x,location);
    finite_coordinate(transform.origin_y,location);
    finite_coordinate(width,location);
    if(grid){
        validate_coordinate_grid(coordinate_bounds(transform,state),location);
        validate_pen_width(width,location);
    }
    GraphCommand command{GraphCommand::Kind::coordinates};
    command.coordinates=transform;
    options.graph(command,location);
    state.width=width;
    state.standard_pen_width=standard_width;
    state.coordinates=transform;
    if(grid)draw_coordinate_grid(options,state,location);
}

void set_graph_caption(const ExecutionOptions& options,GraphState& state,std::u16string caption,SourceLocation location){
    GraphCommand command{GraphCommand::Kind::caption};
    command.text=caption;
    options.graph(command,location);
    state.caption=std::move(caption);
}

void update_turtle_pose(const ExecutionOptions& options,const TurtleState& turtle,SourceLocation location){
    GraphCommand command{GraphCommand::Kind::turtle};
    command.x=turtle.x;
    command.y=turtle.y;
    command.a=turtle.angle;
    command.visible=turtle.visible;
    options.graph(command,location);
}

void move_pen(const ExecutionOptions& options,GraphState& state,double x,double y,bool draw,SourceLocation location){
    if(draw){
        GraphCommand command{GraphCommand::Kind::line};
        command.x=state.x;
        command.y=state.y;
        command.a=x;
        command.b=y;
        set_pen(command,state,location);
        command.argb=command.stroke_argb;
        options.graph(command,location);
    }
    state.x=x;
    state.y=y;
}

void invoke_turtle(std::string_view name,std::span<const Value> arguments,const ExecutionOptions& options,
    GraphState& state,SourceLocation location){
    auto& turtle=state.turtle;
    if(name=="$turtle_init"){
        set_graph_caption(options,state,u"Исполнитель Черепаха WPF",location);
        move_pen(options,state,turtle.x,turtle.y,false,location);
    }else if(name=="$turtle_move"){
        const auto x=finite_coordinate(std::get<double>(arguments[0]),location);
        const auto y=finite_coordinate(std::get<double>(arguments[1]),location);
        move_pen(options,state,x,y,false,location);
        turtle.x=x;
        turtle.y=y;
    }else if(name=="$turtle_forward" || name=="$turtle_back"){
        auto distance=finite_coordinate(std::get<double>(arguments[0]),location);
        if(name=="$turtle_back")distance=-distance;
        const auto angle=std::remainder(turtle.angle,360.0)*(std::numbers::pi/180.0);
        const auto x=finite_coordinate(turtle.x+distance*std::cos(angle),location);
        const auto y=finite_coordinate(turtle.y+distance*std::sin(angle),location);
        move_pen(options,state,x,y,turtle.drawing,location);
        turtle.x=x;
        turtle.y=y;
    }else if(name=="$turtle_turn" || name=="$turtle_left"){
        const auto delta=std::get<double>(arguments[0]);
        turtle.angle=finite_coordinate(turtle.angle+(name=="$turtle_left" ? -delta : delta),location);
    }else if(name=="$turtle_down" || name=="$turtle_up"){
        turtle.drawing=name=="$turtle_down";
        return;
    }else{
        turtle.visible=name=="$turtle_show";
    }
    update_turtle_pose(options,turtle,location);
}

double GraphVector3::* graph_axis_member(std::int32_t axis,SourceLocation location){
    switch(axis){
    case 0:return &GraphVector3::x;
    case 1:return &GraphVector3::y;
    case 2:return &GraphVector3::z;
    default:throw Error("E_RANGE",location,"Invalid Graph3D axis","Неизвестная ось Graph3D");
    }
}

double spatial_pair(std::string_view name,std::span<const Value> arguments,SourceLocation location){
    const auto vector=[&](std::size_t offset){
        return GraphVector3{std::get<double>(arguments[offset]),std::get<double>(arguments[offset+1]),
            std::get<double>(arguments[offset+2])};
    };
    const auto left=vector(0),right=vector(3);
    const auto dot=[](GraphVector3 a,GraphVector3 b){return a.x*b.x+a.y*b.y+a.z*b.z;};
    const auto cross=[](GraphVector3 a,GraphVector3 b){
        return GraphVector3{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
    };
    if(name=="$graph3d_dot")return dot(left,right);
    if(name=="$graph3d_distance"){
        const GraphVector3 difference{left.x-right.x,left.y-right.y,left.z-right.z};
        return std::sqrt(dot(difference,difference));
    }
    if(name=="$graph3d_cross_component")
        return cross(left,right).*graph_axis_member(std::get<std::int32_t>(arguments[6]),location);
    // Independent scaling keeps the angle finite for nonzero vectors near the limits of real.
    const auto scale=[](GraphVector3 v){
        const auto largest=std::max({std::abs(v.x),std::abs(v.y),std::abs(v.z)});
        return GraphVector3{v.x/largest,v.y/largest,v.z/largest};
    };
    const auto a=scale(left),b=scale(right);
    const auto orthogonal=cross(a,b);
    return std::atan2(std::hypot(orthogonal.x,orthogonal.y,orthogonal.z),dot(a,b))*(180.0/std::numbers::pi);
}

GraphRotation checked_axis_rotation(GraphVector3 axis,double angle,SourceLocation location){
    const auto axis_scale=std::max({std::abs(axis.x),std::abs(axis.y),std::abs(axis.z)});
    if(axis_scale==0)throw Error("E_RANGE",location,"Graph3D rotation axis cannot be zero",
        "Ось поворота Graph3D не может быть нулевой");
    const GraphVector3 scaled{axis.x/axis_scale,axis.y/axis_scale,axis.z/axis_scale};
    const auto norm=std::hypot(scaled.x,scaled.y,scaled.z);
    return graph3d::axis_rotation({scaled.x/norm,scaled.y/norm,scaled.z/norm},finite_coordinate(angle,location));
}

Value invoke_graph_scene(std::string_view name,std::span<const Value> arguments,const ExecutionOptions& options,
    GraphState& state,SourceLocation location){
    const auto camera_property=[&](GraphCamera& camera,std::int32_t item)->GraphVector3&{
        if(item==0)return camera.position;
        if(item==1)return camera.look_direction;
        if(item==2)return camera.up_direction;
        throw Error("E_RANGE",location,"Invalid Graph3D camera property","Неизвестное свойство камеры Graph3D");
    };
    if(name=="$graph3d_camera_component"){
        return camera_property(state.camera,std::get<std::int32_t>(arguments[0])).*
            graph_axis_member(std::get<std::int32_t>(arguments[1]),location);
    }
    const auto camera_distance=[&]{
        const auto& position=state.camera.position;
        return std::hypot(position.x,position.y,position.z);
    };
    if(name=="$graph3d_camera_distance")return camera_distance();
    if(name=="$graph3d_background")return static_cast<std::int64_t>(state.background_3d);
    require_graph_host(options,location);
    const auto checked_vector=[&](GraphVector3 value){
        return GraphVector3{
            finite_coordinate(value.x,location),finite_coordinate(value.y,location),finite_coordinate(value.z,location)};
    };
    const auto vector=[&](std::size_t first){
        return checked_vector({std::get<double>(arguments[first]),std::get<double>(arguments[first+1]),
            std::get<double>(arguments[first+2])});
    };
    using Kind=GraphCommand::Kind;
    const auto submit_solid=[&](const GraphCommand& command,const GraphSolid3D& solid){
        state.solids.push_back(solid);
        try { options.graph(command,location); }
        catch(...) { state.solids.pop_back(); throw; }
        return static_cast<std::int64_t>(state.solids.size());
    };
    if(name=="$graph3d_camera_set" || name=="$graph3d_camera_set_distance" ||
        name=="$graph3d_camera_move" || name=="$graph3d_camera_rotate"){
        GraphCommand command{Kind::camera_3d};
        command.camera=state.camera;
        auto& position=command.camera.position;
        if(name=="$graph3d_camera_set"){
            camera_property(command.camera,std::get<std::int32_t>(arguments[3]))=vector(0);
        }else if(name=="$graph3d_camera_set_distance"){
            const auto target=finite_coordinate(std::get<double>(arguments[0]),location);
            const auto largest=std::max({std::abs(position.x),std::abs(position.y),std::abs(position.z)});
            if(largest==0 && target!=0)
                throw Error("E_RANGE",location,"Graph3D camera is at the origin",
                    "Камера Graph3D находится в начале координат");
            if(largest!=0){
                const GraphVector3 direction{position.x/largest,position.y/largest,position.z/largest};
                const auto norm=std::hypot(direction.x,direction.y,direction.z);
                position=checked_vector({(direction.x/norm)*target,(direction.y/norm)*target,(direction.z/norm)*target});
            }
        }else if(name=="$graph3d_camera_move"){
            const auto offset=vector(0);
            position=checked_vector({position.x+offset.x,position.y+offset.y,position.z+offset.z});
        }else{
            auto& look=command.camera.look_direction;
            const auto turn=checked_axis_rotation(vector(0),std::get<double>(arguments[3]),location);
            look=checked_vector(graph3d::rotate_vector(turn,look));
        }
        options.graph(command,location);
        state.camera=command.camera;
    }else if(name=="$graph3d_set_background"){
        GraphCommand command{Kind::background_3d};
        command.argb=static_cast<std::uint32_t>(std::get<std::int64_t>(arguments[0]));
        options.graph(command,location);
        state.background_3d=command.argb;
    }else if(name=="$graph3d_add_triangle"){
        GraphCommand command{Kind::triangle_3d};
        command.solid.kind=GraphSolid3D::Kind::triangle;
        command.solid.triangle={vector(0),vector(3),vector(6)};
        command.solid.argb=static_cast<std::uint32_t>(std::get<std::int64_t>(arguments[9]));
        return submit_solid(command,command.solid);
    }else if(name=="$graph3d_add_box" || name=="$graph3d_add_ellipsoid" || name=="$graph3d_add_cone"){
        const auto center=vector(0),size=vector(3);
        if(size.x<0 || size.y<0 || size.z<0)
            throw Error("E_RANGE",location,"Graph3D solid dimensions must be nonnegative",
                "Размеры фигуры Graph3D должны быть неотрицательными");
        const bool cone=name=="$graph3d_add_cone";
        const auto color=static_cast<std::uint32_t>(std::get<std::int64_t>(arguments[cone ? 7 : 6]));
        const bool ellipsoid=name=="$graph3d_add_ellipsoid";
        const auto shape=cone ? GraphSolid3D::Kind::truncated_cone :
            ellipsoid ? GraphSolid3D::Kind::ellipsoid : GraphSolid3D::Kind::box;
        const auto command_kind=cone ? Kind::truncated_cone_3d : ellipsoid ? Kind::ellipsoid_3d : Kind::box_3d;
        GraphCommand command{command_kind};
        GraphSolid3D solid{shape,center,size,color};
        if(cone){
            solid.dimensions={};
            solid.cone={size.x,size.y,size.z,std::get<bool>(arguments[6])};
            command.solid=solid;
        }else if(ellipsoid)command.ellipsoid={center,size,color};
        else command.box={center,size,color};
        return submit_solid(command,solid);
    }else if(name=="$graph3d_solid_position" || name=="$graph3d_solid_visible" ||
        name=="$graph3d_move_solid" || name=="$graph3d_show_solid" ||
        name=="$graph3d_cone_measure" || name=="$graph3d_set_cone_measure" ||
        name=="$graph3d_top_cap" || name=="$graph3d_set_top_cap" || name=="$graph3d_rotate_solid" ||
        name=="$graph3d_rotate_at" || name=="$graph3d_local_axis" || name=="$graph3d_scale_solid" ||
        name=="$graph3d_move_local" || name=="$graph3d_set_component" ||
        name=="$graph3d_triangle_component" || name=="$graph3d_set_triangle_point" || name=="$graph3d_set_triangle_points"){
        const auto id=std::get<std::int64_t>(arguments[0]);
        if(id<=0 || static_cast<std::uint64_t>(id)>state.solids.size())
            throw Error("E_RANGE",location,"Invalid Graph3D object","Недопустимый объект Graph3D");
        const auto index=static_cast<std::size_t>(id-1);
        auto& current=state.solids[index];
        const auto triangle_index=[&]{
            const auto vertex=static_cast<std::size_t>(std::get<std::int32_t>(arguments[1]));
            if(vertex>=current.triangle.size())
                throw Error("E_RANGE",location,"Invalid Graph3D triangle vertex","Неизвестная вершина треугольника Graph3D");
            return vertex;
        };
        if((name=="$graph3d_triangle_component" || name=="$graph3d_set_triangle_point" || name=="$graph3d_set_triangle_points")
            && current.kind!=GraphSolid3D::Kind::triangle)
            throw Error("E_TYPE",location,"Graph3D object is not a triangle","Объект Graph3D не является треугольником");
        if(name=="$graph3d_triangle_component")
            return current.triangle[triangle_index()].*graph_axis_member(std::get<std::int32_t>(arguments[2]),location);
        if(name=="$graph3d_solid_visible")return current.visible;
        if(name=="$graph3d_solid_position")
            return current.center.*graph_axis_member(std::get<std::int32_t>(arguments[1]),location);
        if(name=="$graph3d_local_axis"){
            const auto axis=std::get<std::int32_t>(arguments[1]);
            constexpr GraphVector3 basis[]{{1,0,0},{0,1,0},{0,0,1}};
            if(axis<0 || axis>2)throw Error("E_RANGE",location,"Invalid Graph3D axis","Неизвестная ось Graph3D");
            const auto direction=graph3d::rotate_vector(current.rotation,basis[axis]);
            return (direction.*graph_axis_member(std::get<std::int32_t>(arguments[2]),location))*current.uniform_scale;
        }
        GraphCommand command{Kind::update_solid_3d};
        command.solid_index=index;
        command.solid=current;
        if(name=="$graph3d_set_triangle_point")command.solid.triangle[triangle_index()]=vector(2);
        else if(name=="$graph3d_set_triangle_points")command.solid.triangle={vector(1),vector(4),vector(7)};
        else if(name=="$graph3d_show_solid")command.solid.visible=std::get<bool>(arguments[1]);
        else if(name=="$graph3d_set_component"){
            const auto component=graph_axis_member(std::get<std::int32_t>(arguments[1]),location);
            command.solid.center.*component=finite_coordinate(std::get<double>(arguments[2]),location);
        }else if(name=="$graph3d_move_solid" || name=="$graph3d_move_local"){
            auto position=vector(1);
            const bool local=name=="$graph3d_move_local";
            if(local)position=graph3d::rotate_vector(current.rotation,position);
            if(local || std::get<bool>(arguments[4])){
                const auto scale=local ? current.uniform_scale : 1.0;
                position={
                    finite_coordinate(std::fma(scale,position.x,current.center.x),location),
                    finite_coordinate(std::fma(scale,position.y,current.center.y),location),
                    finite_coordinate(std::fma(scale,position.z,current.center.z),location)};
            }
            command.solid.center=position;
        }else if(name=="$graph3d_scale_solid"){
            const auto factor=std::get<double>(arguments[1]);
            const auto scale=current.uniform_scale*factor;
            if(!std::isfinite(scale))
                throw Error("E_RANGE",location,"Graph3D scale must be finite","Масштаб Graph3D должен быть конечным");
            const auto& offset=current.pivot_offset;
            const auto displacement=[&](double pivot,double position){
                return finite_coordinate(std::fma(scale,pivot,std::fma(-current.uniform_scale,pivot,position)),location);
            };
            command.solid.center={displacement(offset.x,current.center.x),displacement(offset.y,current.center.y),
                displacement(offset.z,current.center.z)};
            command.solid.uniform_scale=scale;
        }else if(name=="$graph3d_rotate_solid" || name=="$graph3d_rotate_at"){
            const auto extra=checked_axis_rotation(vector(1),std::get<double>(arguments[4]),location);
            if(name=="$graph3d_rotate_at"){
                const auto pivot=vector(5),rotated=graph3d::rotate_vector(extra,pivot);
                const auto offset=graph3d::rotate_vector(current.rotation,
                    {pivot.x-rotated.x,pivot.y-rotated.y,pivot.z-rotated.z});
                command.solid.pivot_offset={
                    finite_coordinate(current.pivot_offset.x+offset.x,location),
                    finite_coordinate(current.pivot_offset.y+offset.y,location),
                    finite_coordinate(current.pivot_offset.z+offset.z,location)};
                const auto scale=current.uniform_scale;
                command.solid.center={
                    finite_coordinate(std::fma(scale,offset.x,current.center.x),location),
                    finite_coordinate(std::fma(scale,offset.y,current.center.y),location),
                    finite_coordinate(std::fma(scale,offset.z,current.center.z),location)};
            }
            command.solid.rotation=graph3d::compose_rotation(current.rotation,extra);
        }else{
            if(current.kind!=GraphSolid3D::Kind::truncated_cone)
                throw Error("E_TYPE",location,"Graph3D object has no conical profile","У объекта Graph3D нет профиля конуса");
            auto& cone=command.solid.cone;
            if(name=="$graph3d_top_cap")return cone.top_cap;
            if(name=="$graph3d_set_top_cap")cone.top_cap=std::get<bool>(arguments[1]);
            else{
                const auto field=static_cast<GraphConeMeasure>(std::get<std::int32_t>(arguments[1]));
                double* measure=nullptr;
                switch(field){
                case GraphConeMeasure::height:measure=&cone.height;break;
                case GraphConeMeasure::base_radius:case GraphConeMeasure::radius:measure=&cone.base_radius;break;
                case GraphConeMeasure::top_radius:measure=&cone.top_radius;break;
                }
                if(!measure)throw Error("E_RANGE",location,"Invalid Graph3D conical dimension","Неизвестный размер конуса Graph3D");
                if(name=="$graph3d_cone_measure")return *measure;
                const auto value=finite_coordinate(std::get<double>(arguments[2]),location);
                if(value<0)throw Error("E_RANGE",location,"Graph3D conical dimensions must be nonnegative",
                    "Размеры конуса Graph3D должны быть неотрицательными");
                *measure=value;
                if(field==GraphConeMeasure::radius)cone.top_radius=value;
            }
        }
        options.graph(command,location);
        current=command.solid;
    }else if(name=="$graph3d_save"){
        GraphCommand command{Kind::save_3d};
        if(const auto filename=std::get_if<std::u16string>(&arguments[0]))command.text=*filename;
        options.graph(command,location);
    }else if(name=="$graph3d_hide_guides"){
        options.graph(GraphCommand{Kind::hide_guides_3d},location);
    }
    return std::int32_t{0};
}

} // namespace

static std::size_t plot_index(std::int64_t id,const GraphState& state,SourceLocation location){
    if(id<=0 || static_cast<std::uint64_t>(id)>state.plots.size())
        throw Error("E_RANGE",location,"Invalid PlotWPF chart","Недопустимый график PlotWPF");
    return static_cast<std::size_t>(id-1);
}

static std::size_t plot_series_index(const Value& index,std::size_t count,SourceLocation location){
    const auto value=std::get<std::int32_t>(index);
    if(value<0 || static_cast<std::size_t>(value)>=count){
        const auto ordinal=std::to_string(value),series=std::to_string(count);
        throw Error("E_BOUNDS",location,"PlotWPF series index "+ordinal+" is outside a chart with "+series+" series",
            "Индекс ряда "+ordinal+" выходит за границы графика PlotWPF. Количество рядов "+series);
    }
    return static_cast<std::size_t>(value);
}

static GraphMarker plot_marker(const Value& value,SourceLocation location){
    const auto ordinal=std::get<std::int32_t>(value);
    if(ordinal<0 || ordinal>4)
        throw Error("E_RANGE",location,"Invalid PlotWPF marker type","Недопустимый тип маркера PlotWPF");
    return static_cast<GraphMarker>(ordinal+1);
}

static Value plot_attributes(std::string_view name,std::span<const Value> arguments,const ExecutionOptions& options,
    GraphState& state,SourceLocation location){
    using Kind=GraphCommand::Kind;
    const auto chart=plot_index(std::get<std::int64_t>(arguments[0]),state,location);
    if(name=="$plot_title" || name=="$plot_range"){
        const bool title=name=="$plot_title";
        GraphCommand command{title ? Kind::plot_title : Kind::plot_range};
        command.chart_index=chart;
        if(title)command.text=string_text(arguments[1]);
        else{
            command.x=finite_coordinate(std::get<double>(arguments[1]),location);
            command.y=finite_coordinate(std::get<double>(arguments[2]),location);
            command.a=finite_coordinate(std::get<double>(arguments[3]),location);
            command.b=finite_coordinate(std::get<double>(arguments[4]),location);
            if(command.a<=0 || command.b<=0 || !std::isfinite(command.x+command.a) ||
                !std::isfinite(command.y+command.b))
                throw Error("E_RANGE",location,"Invalid PlotWPF rectangle","Недопустимый диапазон PlotWPF");
        }
        options.graph(command,location);
        return std::int32_t{0};
    }

    const auto index=plot_series_index(arguments[1],state.plots[chart].size(),location);
    auto& series=state.plots[chart][index];
    if(name=="$plot_series_ref")return std::int32_t{0};
    if(name=="$plot_series_color")return static_cast<std::int64_t>(series.argb);
    GraphCommand command{Kind::plot_color};
    command.chart_index=chart;
    command.series_index=index;
    if(name=="$plot_set_color"){
        command.argb=static_cast<std::uint32_t>(std::get<std::int64_t>(arguments[2]));
        options.graph(command,location);
        series.argb=command.argb;
    }else if(name=="$plot_set_thickness"){
        command.kind=Kind::plot_thickness;
        command.width=finite_coordinate(std::get<double>(arguments[2]),location);
        if(command.width<0)
            throw Error("E_RANGE",location,"Invalid PlotWPF thickness","Недопустимая толщина линии PlotWPF");
        options.graph(command,location);
    }else if(name=="$plot_set_marker" && series.marker!=GraphMarker::none){
        command.kind=Kind::plot_marker;
        command.marker=plot_marker(arguments[2],location);
        options.graph(command,location);
        series.marker=command.marker;
    }
    return std::int32_t{0};
}

static Value plot_grid(std::string_view name,std::span<const Value> arguments,const ExecutionOptions& options,
    GraphState& state,SourceLocation location){
    using Kind=GraphCommand::Kind;
    if(name=="$plot_grid_create"){
        const auto rows=std::get<std::int32_t>(arguments[0]),columns=std::get<std::int32_t>(arguments[1]);
        const auto margin=std::get<std::int32_t>(arguments[2]);
        if(rows<0 || columns<0)
            throw Error("E_RANGE",location,"PlotWPF grid dimensions must be nonnegative",
                "Число строк и столбцов сетки PlotWPF должно быть неотрицательным");
        GraphCommand command{Kind::plot_grid_create};
        command.plot_grid=state.active_plot_grid;
        command.grid_rows=rows;
        command.grid_columns=columns;
        state.plot_grids.push_back({rows,columns,static_cast<double>(margin)});
        try { options.graph(command,location); }
        catch(...) { state.plot_grids.pop_back(); throw; }
        state.active_plot_grid=state.plot_grids.size()-1;
        return static_cast<std::int64_t>(state.plot_grids.size());
    }

    const auto id=std::get<std::int64_t>(arguments[0]);
    if(id<=0 || static_cast<std::uint64_t>(id)>state.plot_grids.size())
        throw Error("E_RANGE",location,"Invalid PlotWPF grid","Недопустимая сетка PlotWPF");
    const auto index=static_cast<std::size_t>(id-1);
    auto& grid=state.plot_grids[index];
    if(name=="$plot_grid_rows")return grid.rows;
    if(name=="$plot_grid_columns")return grid.columns;
    if(name=="$plot_grid_margin")return grid.margin;
    if(name=="$plot_grid_set_margin"){
        grid.margin=finite_coordinate(std::get<double>(arguments[1]),location);
        return std::int32_t{0};
    }
    const auto count=std::get<std::int32_t>(arguments[1]);
    if(count<=0)return std::int32_t{0};
    GraphCommand command{Kind::plot_grid_resize};
    command.plot_grid=index;
    const auto rows=name=="$plot_grid_set_rows" ? count : grid.rows;
    const auto columns=name=="$plot_grid_set_columns" ? count : grid.columns;
    command.grid_rows=rows;
    command.grid_columns=columns;
    options.graph(command,location);
    grid.rows=rows;
    grid.columns=columns;
    return std::int32_t{0};
}

Value invoke_graph_command(std::string_view name,std::span<const Value> arguments,
    const ExecutionOptions& options,GraphState& state,SourceLocation location){
    if(name=="$graph_color_channel"){
        const auto color=static_cast<std::uint32_t>(std::get<std::int64_t>(arguments[0]));
        const auto channel=std::get<std::int32_t>(arguments[1]);
        if(channel<0 || channel>3)throw Error("E_RANGE",location,"Invalid color channel");
        return static_cast<std::uint8_t>(color>>(24-8*channel));
    }

    if(name=="$graph_rect_dimension"){
        const auto size=std::get<double>(arguments[0]);
        if(size<0)throw Error("E_RANGE",location,"GraphWPF rectangle dimensions must be nonnegative",
            "Размеры прямоугольника GraphWPF должны быть неотрицательными");
        return size;
    }
    if(name=="$graph3d_dimension"){
        const auto size=std::get<double>(arguments[0]);
        if(size<0)throw Error("E_RANGE",location,"Graph3D size coordinates must be nonnegative",
            "Размеры Graph3D должны быть неотрицательными");
        return size;
    }
    if(name=="$graph2d_angle"){
        const auto sine=std::get<double>(arguments[0]),cosine=std::get<double>(arguments[1]);
        // Framework Math.Atan2 differs from libm when both arguments are infinite.
        if(std::isinf(sine) && std::isinf(cosine))return std::numeric_limits<double>::quiet_NaN();
        return std::atan2(sine,cosine)*(180.0/std::numbers::pi);
    }
    if(name=="$graph2d_parse_coordinate"){
        const auto axis=std::get<std::int32_t>(arguments[1]);
        if(axis<0 || axis>1)throw runtime_error(RuntimeError::invalid_bytecode,location);
        return parse_graph_planar(arguments[0],location,options)[static_cast<std::size_t>(axis)];
    }
    if(name=="$graph3d_length" || name=="$graph3d_length_squared"){
        const auto x=std::get<double>(arguments[0]),y=std::get<double>(arguments[1]),z=std::get<double>(arguments[2]);
        const auto squared=x*x+y*y+z*z;
        return name=="$graph3d_length" ? std::sqrt(squared) : squared;
    }
    if(name=="$graph3d_dot" || name=="$graph3d_cross_component" || name=="$graph3d_angle" || name=="$graph3d_distance")
        return spatial_pair(name,arguments,location);
    if(name.starts_with("$graph3d_"))return invoke_graph_scene(name,arguments,options,state,location);
    if(name=="$graph_image_width" || name=="$graph_image_height"){
        if(!options.graph_image_size)
            throw Error("E_UI",location,"GraphWPF bitmap dimensions require a Qt runner",
                "Для определения размера изображения GraphWPF нужен запуск через Qt");
        const auto filename=std::get_if<std::u16string>(&arguments[0]);
        const auto size=options.graph_image_size(filename ? std::u16string_view(*filename) : std::u16string_view{},location);
        return name=="$graph_image_width" ? size.width : size.height;
    }
    require_graph_host(options,location);

    if(name.starts_with("$plot_grid_"))return plot_grid(name,arguments,options,state,location);
    if(name.starts_with("$plot_"))return plot_attributes(name,arguments,options,state,location);

    if(name.starts_with("$turtle_")){
        invoke_turtle(name,arguments,options,state,location);
        return std::int32_t{0};
    }
    if(name=="$graph_math_coords" || name=="$graph_standard_coords"){
        set_graph_coordinates(name,arguments,options,state,location);
        return std::int32_t{0};
    }
    if(name=="$graph_draw_grid"){
        if(!state.coordinates.mathematical)
            throw Error("E_RANGE",location,"GraphWPF DrawGrid requires mathematical coordinates",
                "Рисование координатной сетки возможно только в математическом режиме");
        validate_coordinate_grid(coordinate_bounds(state.coordinates,state),location);
        draw_coordinate_grid(options,state,location);
        return std::int32_t{0};
    }
    if(name=="$graph_xmin" || name=="$graph_xmax" || name=="$graph_ymin" || name=="$graph_ymax"){
        const auto bounds=coordinate_bounds(state.coordinates,state);
        if(name=="$graph_xmin")return bounds.xmin;
        if(name=="$graph_xmax")return bounds.xmax;
        if(name=="$graph_ymin")return bounds.ymin;
        return bounds.ymax;
    }
    if(name=="$graph_canvas_width")return state.canvas_width;
    if(name=="$graph_canvas_height")return state.canvas_height;
    if(name=="$graph_canvas_caption")return state.caption;
    if(name=="$graph_arrow_size_along")return state.arrow_size_along;
    if(name=="$graph_arrow_size_across")return state.arrow_size_across;
    if(name=="$graph_set_arrow_size_along" || name=="$graph_set_arrow_size_across"){
        auto& size=name=="$graph_set_arrow_size_along" ? state.arrow_size_along : state.arrow_size_across;
        size=finite_coordinate(std::get<double>(arguments[0]),location);
        return std::int32_t{0};
    }
    if(name=="$graph_pen_x")return state.x;
    if(name=="$graph_pen_y")return state.y;
    if(name=="$graph_pen_width")return state.width;
    if(name=="$graph_round_cap")return state.round_cap;
    if(name=="$graph_pen_color")return static_cast<std::int64_t>(state.pen);
    if(name=="$graph_brush_color")return static_cast<std::int64_t>(state.brush);
    if(name=="$graph_font_name")return state.font_family;
    if(name=="$graph_font_size")return state.font_size;
    if(name=="$graph_font_color")return static_cast<std::int64_t>(state.font_color);
    if(name=="$graph_set_font_name"){
        state.font_family=std::get<std::u16string>(arguments[0]);
        state.font_style=GraphFontStyle::normal;
        return std::int32_t{0};
    }
    if(name=="$graph_set_font_size"){
        state.font_size=finite_coordinate(std::get<double>(arguments[0]),location);
        return std::int32_t{0};
    }
    if(name=="$graph_set_font_color"){
        state.font_color=static_cast<std::uint32_t>(std::get<std::int64_t>(arguments[0]));
        return std::int32_t{0};
    }
    if(name=="$graph_set_font_style"){
        const auto style=std::get<std::int32_t>(arguments[0]);
        if(style<0 || style>static_cast<int>(GraphFontStyle::bold_italic))
            throw Error("E_RANGE",location,"Invalid GraphWPF font style","Недопустимый стиль шрифта GraphWPF");
        state.font_style=static_cast<GraphFontStyle>(style);
        return std::int32_t{0};
    }
    const bool draw_rectangle=name=="$graph_draw_text" || name=="$graph_draw_rect_text";
    if(name=="$graph_text_out" || draw_rectangle || name=="$graph_text_width" || name=="$graph_text_height"){
        if(state.font_size<=0)
            throw Error("E_RANGE",location,"GraphWPF font size must be positive","Размер шрифта GraphWPF должен быть положительным");
        GraphCommand command{GraphCommand::Kind::text_out};
        command.font_family=state.font_family;
        command.font_size=state.font_size;
        command.font_style=state.font_style;
        if(name=="$graph_text_width" || name=="$graph_text_height"){
            if(!options.graph_text_metrics)
                throw Error("E_UI",location,"GraphWPF font metrics require a Qt runner",
                    "Для измерения текста GraphWPF нужен запуск через Qt");
            command.text=std::get<std::u16string>(arguments[0]);
            const auto metrics=options.graph_text_metrics(command,location);
            return name=="$graph_text_width" ? metrics.width : metrics.height;
        }
        command.x=finite_coordinate(std::get<double>(arguments[0]),location);
        command.y=finite_coordinate(std::get<double>(arguments[1]),location);
        std::size_t next=2;
        if(draw_rectangle){
            command.a=finite_coordinate(std::get<double>(arguments[next++]),location);
            command.b=finite_coordinate(std::get<double>(arguments[next++]),location);
        }
        command.text=std::get<std::u16string>(arguments[next++]);
        const auto color=std::get<std::int64_t>(arguments[next++]);
        const auto align=std::get<std::int32_t>(arguments[next++]);
        if(align<0 || align>static_cast<int>(GraphTextAlignment::right_bottom))
            throw Error("E_RANGE",location,"Invalid GraphWPF text alignment","Недопустимое выравнивание текста GraphWPF");
        // The original GRect overload uses the shared font color.
        command.argb=color<0 || name=="$graph_draw_rect_text" ? state.font_color : static_cast<std::uint32_t>(color);
        command.text_alignment=static_cast<GraphTextAlignment>(align);
        command.start_angle=finite_coordinate(std::get<double>(arguments[next]),location);
        options.graph(command,location);
        return std::int32_t{0};
    }
    if(name=="$graph_set_pen_width"){state.width=std::get<double>(arguments[0]);return std::int32_t{0};}
    if(name=="$graph_set_round_cap"){state.round_cap=std::get<bool>(arguments[0]);return std::int32_t{0};}
    if(name=="$graph_set_pen_color"){
        state.pen=static_cast<std::uint32_t>(std::get<std::int64_t>(arguments[0]));
        return std::int32_t{0};
    }
    if(name=="$graph_set_brush_color"){
        state.brush=static_cast<std::uint32_t>(std::get<std::int64_t>(arguments[0]));
        return std::int32_t{0};
    }

    const auto coordinate=[&](std::size_t index) {
        return finite_coordinate(std::get<double>(arguments[index]),location);
    };
    using Kind=GraphCommand::Kind;
    GraphCommand command{Kind::close};
    if(name=="$graph_draw_image"){
        command.kind=Kind::image;
        command.x=coordinate(0);
        command.y=coordinate(1);
        command.a=coordinate(2);
        command.b=coordinate(3);
        command.scaled=std::get<bool>(arguments[5]);
        if(const auto filename=std::get_if<std::u16string>(&arguments[4]))command.text=*filename;
        options.graph(command,location);
        return std::int32_t{0};
    }
    if(name=="$graph_pixel"){
        command.kind=Kind::rectangle;
        command.x=coordinate(0);
        command.y=coordinate(1);
        command.a=1;
        command.b=1;
        const auto color=static_cast<std::uint32_t>(std::get<std::int64_t>(arguments[2]));
        set_shape_style(command,state,color,2|4,location);
        options.graph(command,location);
        return std::int32_t{0};
    }
    if(name=="$graph_pen_motion"){
        const auto mode=std::get<std::int32_t>(arguments[2]);
        auto x=coordinate(0),y=coordinate(1);
        if(mode&1){
            x=finite_coordinate(state.x+x,location);
            y=finite_coordinate(state.y+y,location);
        }
        move_pen(options,state,x,y,(mode&2)!=0,location);
        return std::int32_t{0};
    }
    if(name=="$graph_caption"){
        const auto text=std::get_if<std::u16string>(&arguments[0]);
        set_graph_caption(options,state,text ? *text : std::u16string{},location);
        return std::int32_t{0};
    }
    if(name=="$graph_resize" || name=="$graph_set_canvas_width" || name=="$graph_set_canvas_height"){
        auto width=state.canvas_width,height=state.canvas_height;
        if(name=="$graph_resize"){width=coordinate(0);height=coordinate(1);}
        else if(name=="$graph_set_canvas_width")width=coordinate(0);
        else height=coordinate(0);
        resize_graph_window(options,state,width,height,location);
        return std::int32_t{0};
    }
    if(name=="$graph_save"){
        command.kind=Kind::save;
        if(const auto text=std::get_if<std::u16string>(&arguments[0])) command.text=*text;
    }else if(name=="$graph_clear"){
        command.kind=Kind::clear;
        command.argb=static_cast<std::uint32_t>(std::get<std::int64_t>(arguments[0]));
    }else if(name!="$graph_close"){
        command.x=coordinate(0);
        command.y=coordinate(1);
        const bool angular=name=="$graph_arc" || name=="$graph_sector";
        const bool arrow=name=="$graph_arrow";
        command.kind=angular ? (name=="$graph_arc" ? Kind::arc : Kind::sector)
            : name=="$graph_line" || arrow ? Kind::line
            : name=="$graph_rectangle" ? Kind::rectangle : Kind::ellipse;
        command.a=coordinate(2);
        if(angular){
            command.b=command.a;
            auto start=coordinate(3);
            auto end=coordinate(4);
            if(start>end)std::swap(start,end);
            // WPF swaps the endpoints and leaves a tiny gap for full turns.
            const auto sweep=end-start;
            command.start_angle=sweep>=360 ? 0 : std::fmod(start,360);
            command.sweep_angle=sweep>=360 ? 359.9999 : sweep;
            finite_coordinate(2*command.a,location);
            finite_coordinate(command.x-command.a,location);
            finite_coordinate(command.y-command.a,location);
        }else{
            command.b=coordinate(3);
        }
        if(command.kind==Kind::rectangle){
            // GraphWPF treats a negative rectangle dimension as drawing backwards.
            if(command.a<0)command.x=finite_coordinate(command.x+command.a,location);
            if(command.b<0)command.y=finite_coordinate(command.y+command.b,location);
            command.a=std::abs(command.a);
            command.b=std::abs(command.b);
        }else if(command.kind==Kind::ellipse){
            command.a=std::abs(command.a);
            command.b=std::abs(command.b);
        }
        if(angular && command.a<0)
            throw Error("E_RANGE",location,"GraphWPF shape dimensions must be nonnegative",
                "Размеры фигур GraphWPF должны быть неотрицательными");
        const auto color_index=angular ? 5U : 4U;
        const auto argb=static_cast<std::uint32_t>(std::get<std::int64_t>(arguments[color_index]));
        const auto flags=std::get<std::int32_t>(arguments[color_index+1]);
        set_shape_style(command,state,argb,flags,location);
        if(arrow){
            draw_arrow(options,state,command,location);
            return std::int32_t{0};
        }
    }
    options.graph(command,location);
    return std::int32_t{0};
}

namespace {

std::uint32_t bitmap_pixel(const Value& value){
    const auto& color=std::get<std::shared_ptr<Aggregate>>(value);
    std::uint32_t argb=0;
    for(const auto& channel:color->items)argb=(argb<<8)|std::get<std::uint8_t>(channel->value);
    return argb;
}

template<class Sample>
void submit_pixel_block(Values& values,const ExecutionOptions& options,GraphCommand command,
    std::int32_t w,std::int32_t h,SourceLocation location,Sample sample){
    const auto count=static_cast<std::uint64_t>(w)*static_cast<std::uint64_t>(h);
    if(count>options.instruction_limit)throw runtime_error(RuntimeError::instruction_limit,location);
    if(count>values.remaining)throw runtime_error(RuntimeError::allocation_limit,location);
    const auto width=static_cast<std::size_t>(w);
    std::vector<std::uint32_t> pixels;
    if(count>pixels.max_size())throw runtime_error(RuntimeError::allocation_limit,location);
    try{pixels.resize(static_cast<std::size_t>(count));}
    catch(const std::bad_alloc&){throw runtime_error(RuntimeError::allocation_limit,location);}
    values.remaining-=static_cast<std::size_t>(count);
    std::uint64_t processed=0;
    // Visit each column in Pascal order, storing the samples in bitmap row order.
    for(std::int32_t x=0;x<w;++x){
        for(std::int32_t y=0;y<h;++y){
            if((processed++&255U)==0 && options.cancelled && options.cancelled())
                throw runtime_error(RuntimeError::cancelled,location);
            pixels[static_cast<std::size_t>(y)*width+x]=sample(x,y);
        }
    }
    command.a=w;
    command.b=h;
    command.pixels=pixels;
    options.graph(command,location);
}

} // namespace

void invoke_graph_pixels(Values& values,std::span<const Value> arguments,const ExecutionOptions& options){
    const auto location=values.location;
    require_graph_host(options,location);
    GraphCommand command{GraphCommand::Kind::pixels};
    command.x=finite_coordinate(std::get<double>(arguments[0]),location);
    command.y=finite_coordinate(std::get<double>(arguments[1]),location);
    if(arguments.size()==5){
        const auto w=std::get<std::int32_t>(arguments[2]),h=std::get<std::int32_t>(arguments[3]);
        if(w<=0 || h<=0)return;
        const auto& callback=std::get<std::shared_ptr<Aggregate>>(arguments[4]);
        command.kind=GraphCommand::Kind::pixel_cells;
        submit_pixel_block(values,options,command,w,h,location,[&](std::int32_t x,std::int32_t y){
            const std::array<Value,2> actual{x,y};
            return bitmap_pixel(values.invoke_value(callback,actual));
        });
        return;
    }
    const auto& source=std::get<std::shared_ptr<Aggregate>>(arguments[2]);
    if(!source || source->nil)throw runtime_error(RuntimeError::nil_reference,location);
    const auto left=std::get<std::int32_t>(arguments[3]),top=std::get<std::int32_t>(arguments[4]);
    const bool region=std::get<bool>(arguments[7]);
    const bool cells=std::get<bool>(arguments[8]);
    const auto w=region ? std::get<std::int32_t>(arguments[5]) : static_cast<std::int32_t>(source->rows);
    const auto h=region ? std::get<std::int32_t>(arguments[6]) : static_cast<std::int32_t>(source->columns);
    if(cells && (w==0 || h==0))return;
    if(w<=0 || h<=0)
        throw Error("E_RANGE",location,"GraphWPF bitmap region dimensions must be positive",
            "Размеры участка изображения GraphWPF должны быть положительными");
    if(left<0 || top<0 || static_cast<std::uint64_t>(left)+w>source->rows ||
        static_cast<std::uint64_t>(top)+h>source->columns)
        throw runtime_error(RuntimeError::index_bounds,location);
    if(cells)command.kind=GraphCommand::Kind::pixel_cells;
    submit_pixel_block(values,options,command,w,h,location,[&](std::int32_t x,std::int32_t y){
        const auto index=(static_cast<std::size_t>(left)+x)*source->columns+
            static_cast<std::size_t>(top)+y;
        return bitmap_pixel(source->items[index]->value);
    });
}

void invoke_graph_path(Values& values,std::span<const Value> arguments,const ExecutionOptions& options,
    const GraphState& state){
    const auto location=values.location;
    require_graph_host(options,location);
    const auto& input=std::get<std::shared_ptr<Aggregate>>(arguments[0]);
    if(!input || input->nil)throw runtime_error(RuntimeError::nil_reference,location);
    const auto count=input->items.size();
    const auto flags=std::get<std::int32_t>(arguments[2]);
    const auto element=type_info(values.program,input->type).element;
    const bool segments=type_info(values.program,element).kind==CompoundKind::tuple;
    if(!count){
        if(segments)return;
        throw runtime_error(RuntimeError::index_bounds,location);
    }
    const auto point_count=segments ? count*2 : count;
    if(point_count>options.instruction_limit)throw runtime_error(RuntimeError::instruction_limit,location);
    if(point_count>values.remaining)throw runtime_error(RuntimeError::allocation_limit,location);

    std::vector<GraphPoint> vertices;
    try { vertices.reserve(point_count); }
    catch(const std::bad_alloc&) { throw runtime_error(RuntimeError::allocation_limit,location); }
    values.remaining-=point_count;
    const auto append=[&](const Value& input_point){
        const auto& point=std::get<std::shared_ptr<Aggregate>>(input_point);
        vertices.push_back({finite_coordinate(std::get<double>(point->items[0]->value),location),
                            finite_coordinate(std::get<double>(point->items[1]->value),location)});
    };
    for(std::size_t n=0;n<count;++n){
        if((n&255U)==0 && options.cancelled && options.cancelled())
            throw runtime_error(RuntimeError::cancelled,location);
        const auto& item=input->items[n]->value;
        if(segments){
            const auto& pair=std::get<std::shared_ptr<Aggregate>>(item);
            append(pair->items[0]->value);
            append(pair->items[1]->value);
        }else append(item);
    }

    const auto color=static_cast<std::uint32_t>(std::get<std::int64_t>(arguments[1]));
    using Kind=GraphCommand::Kind;
    GraphCommand command{segments ? Kind::line : (flags&8)!=0 ? Kind::polygon : Kind::polyline};
    set_shape_style(command,state,color,flags,location);
    if(segments){
        for(std::size_t n=0;n<vertices.size();n+=2){
            if((n&511U)==0 && options.cancelled && options.cancelled())
                throw runtime_error(RuntimeError::cancelled,location);
            command.x=vertices[n].x;
            command.y=vertices[n].y;
            command.a=vertices[n+1].x;
            command.b=vertices[n+1].y;
            options.graph(command,location);
        }
    }else{
        command.vertices=vertices;
        options.graph(command,location);
    }
}

Value invoke_plot_series(Values& values,std::span<const Value> arguments,const ExecutionOptions& options,
    GraphState& state,ArrayOperation method){
    const auto location=values.location;
    require_graph_host(options,location);
    const auto& x=std::get<std::shared_ptr<Aggregate>>(arguments[0]);
    const auto& y=std::get<std::shared_ptr<Aggregate>>(arguments[1]);
    if(!x || x->nil || !y || y->nil)throw runtime_error(RuntimeError::nil_reference,location);
    const auto count=std::min(x->items.size(),y->items.size());
    if(count>options.instruction_limit)throw runtime_error(RuntimeError::instruction_limit,location);
    if(count>values.remaining)throw runtime_error(RuntimeError::allocation_limit,location);
    const auto id=std::get<std::int64_t>(arguments[2]);
    const bool changing=method==ArrayOperation::plot_change;
    const bool markers=method==ArrayOperation::plot_markers;
    const bool creating=!changing && id==0;
    using Kind=GraphCommand::Kind;
    const auto operation=changing ? Kind::plot_change : markers ? Kind::plot_markers : Kind::plot_line;
    GraphCommand command{creating ? Kind::plot_create : operation};
    command.chart_index=creating ? state.plots.size() : plot_index(id,state,location);
    if(changing)command.series_index=plot_series_index(arguments[3],state.plots[command.chart_index].size(),location);
    else command.argb=static_cast<std::uint32_t>(std::get<std::int64_t>(arguments[3]));
    if(creating && state.active_plot_grid){
        command.plot_grid=state.active_plot_grid;
        command.grid_margin=state.plot_grids[*command.plot_grid].margin;
    }
    command.width=1.4;
    if(markers){
        const auto size=finite_coordinate(std::get<double>(arguments[5]),location);
        if(size<0)throw Error("E_RANGE",location,"Invalid PlotWPF marker size","Недопустимый размер маркера PlotWPF");
        command.marker=plot_marker(arguments[4],location);
        command.marker_size=size;
    }
    std::vector<GraphPoint> vertices;
    try { vertices.reserve(count); }
    catch(const std::bad_alloc&) { throw runtime_error(RuntimeError::allocation_limit,location); }
    for(std::size_t n=0;n<count;++n){
        if((n&255U)==0 && options.cancelled && options.cancelled())
            throw runtime_error(RuntimeError::cancelled,location);
        vertices.push_back({finite_coordinate(std::get<double>(x->items[n]->value),location),
                            finite_coordinate(std::get<double>(y->items[n]->value),location)});
    }
    command.vertices=vertices;
    const PlotSeriesState series{command.argb,command.marker};
    if(creating){
        state.plots.push_back({series});
        try { options.graph(command,location); }
        catch(...) { state.plots.pop_back(); throw; }
    }else if(changing)options.graph(command,location);
    else{
        auto& current=state.plots[command.chart_index];
        current.push_back(series);
        try { options.graph(command,location); }
        catch(...) { current.pop_back(); throw; }
    }
    values.remaining-=count;
    if(changing)return std::int32_t{0};
    if(creating)return static_cast<std::int64_t>(state.plots.size());
    return id;
}

} // namespace abc
