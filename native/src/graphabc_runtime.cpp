#include "graphabc_runtime.hpp"
#include "graphabc_path.hpp"
#include "graphabc_window.hpp"
#include "abc/graph_command.hpp"
#include "runtime_values.hpp"
#include <array>
#include <algorithm>
#include <bit>
#include <vector>

namespace abc {
namespace {
void check_view_size(std::int32_t width,std::int32_t height,SourceLocation at){
    if(width<1 || height<1 || width>16384 || height>16384 || std::uint64_t(width)*height>67108864)
        throw Error("E_LIMIT",at,"Invalid GraphABC window dimensions","Недопустимый размер окна GraphABC");
}
void initialize_graphabc(const ExecutionOptions& options,GraphABCState& state,SourceLocation at){
    if(state.initialized)return;
    if(!options.graph || !options.graph_screen_size)
        throw Error("E_GRAPHICS",at,"GraphABC drawing requires a graphical host","Для рисования GraphABC нужна графическая среда");
    const auto screen=options.graph_screen_size(at);
    if(screen.width<1 || screen.height<1 || screen.width>16384 || screen.height>16384
        || std::uint64_t(screen.width)*screen.height>67108864)
        throw Error("E_LIMIT",at,"GraphABC screen buffer exceeds the image limit","Экранный буфер GraphABC превышает лимит изображения");
    state.screen_width=screen.width;state.screen_height=screen.height;
    GraphCommand command{GraphCommand::Kind::canvas_init};command.surface=GraphSurface::abc;
    command.x=screen.width;command.y=screen.height;command.a=state.width;command.b=state.height;
    options.graph(command,at);
    command=GraphCommand{GraphCommand::Kind::caption};command.surface=GraphSurface::abc;command.text=state.caption;
    options.graph(command,at);state.initialized=true;
}
}
void invoke_graphabc_path(Values& values,std::span<const Value> args,const ExecutionOptions& options,GraphABCState& state){
    const auto at=values.location;
    const auto id=std::get<std::int32_t>(args[1]);
    if(id<0 || static_cast<std::size_t>(id)>=std::size(graphabc_paths))
        throw runtime_error(RuntimeError::invalid_bytecode,at);
    const auto& path=graphabc_paths[id];
    const auto& input=std::get<std::shared_ptr<Aggregate>>(args[0]);
    if(!input || input->nil)throw runtime_error(RuntimeError::nil_reference,at);
    const auto count=input->items.size();
    const auto minimum=!path.stroke ? 1U : path.kind==GraphCommand::Kind::closed_curve ? 3U : 2U;
    if(count<minimum)
        throw Error("E_ARGUMENT",at,"Too few points for GraphABC "+std::string(path.name),
            "Недостаточно точек для GraphABC "+std::string(path.name));
    if(count>options.instruction_limit)throw runtime_error(RuntimeError::instruction_limit,at);
    if(count>values.remaining)throw runtime_error(RuntimeError::allocation_limit,at);
    std::vector<GraphPoint> vertices;
    try { vertices.reserve(count); }
    catch(const std::bad_alloc&) { throw runtime_error(RuntimeError::allocation_limit,at); }
    values.remaining-=count;
    for(std::size_t i=0;i<count;++i){
        if((i&255U)==0 && options.cancelled && options.cancelled())
            throw runtime_error(RuntimeError::cancelled,at);
        const auto& p=std::get<std::shared_ptr<Aggregate>>(input->items[i]->value);
        if(!p || p->nil)throw runtime_error(RuntimeError::nil_reference,at);
        vertices.push_back({double(std::get<std::int32_t>(p->items[0]->value)),
                            double(std::get<std::int32_t>(p->items[1]->value))});
    }
    initialize_graphabc(options,state,at);
    GraphCommand command{path.kind};
    command.surface=GraphSurface::abc;command.vertices=vertices;command.antialias=state.smoothing;
    if(path.fill && count>=3){
        command.fill=true;command.stroke=false;command.argb=command.fill_argb=state.brush_argb;
        options.graph(command,at);
    }
    if(path.stroke){
        command.fill=false;command.stroke=true;command.argb=command.stroke_argb=state.pen_argb;
        command.width=state.pen_width;
        options.graph(command,at);
    }
}

Value invoke_graphabc(std::string_view name,std::span<const Value> args,const ExecutionOptions& options,GraphABCState& state,SourceLocation at){
    if((name=="$graphabc_pen_argb" || name=="$graphabc_pen_flags" || name=="$graphabc_pen_name") && state.pen_flags==0){
        state.pen_flags=2;state.pen_name=NilString{};
    }
    if((name=="$graphabc_brush_argb" || name=="$graphabc_brush_flags" || name=="$graphabc_brush_name") && state.brush_flags==0){
        state.brush_flags=2;state.brush_name=NilString{};
    }
    if(name=="$graphabc_width")return state.width;
    if(name=="$graphabc_height")return state.height;
    if(name=="$graphabc_center_x")return state.width/2;
    if(name=="$graphabc_center_y")return state.height/2;
    if(name=="$graphabc_caption")return state.caption;
    if(name=="$graphabc_pen_argb")return std::bit_cast<std::int32_t>(state.pen_argb);
    if(name=="$graphabc_pen_flags")return state.pen_flags;
    if(name=="$graphabc_pen_name")return state.pen_name;
    if(name=="$graphabc_brush_argb")return std::bit_cast<std::int32_t>(state.brush_argb);
    if(name=="$graphabc_brush_flags")return state.brush_flags;
    if(name=="$graphabc_brush_name")return state.brush_name;
    if(name=="$graphabc_pen_width")return static_cast<double>(state.pen_width);
    if(name=="$graphabc_pen_x")return state.pen_x;
    if(name=="$graphabc_pen_y")return state.pen_y;
    if(name=="$graphabc_smoothing")return state.smoothing;
    if(name=="$graphabc_set_pen_color"){
        state.pen_argb=std::bit_cast<std::uint32_t>(std::get<std::int32_t>(args[0]));state.pen_flags=std::get<std::int32_t>(args[1]);state.pen_name=args[2];return std::int32_t{0};
    }
    if(name=="$graphabc_set_brush_color"){
        state.brush_argb=std::bit_cast<std::uint32_t>(std::get<std::int32_t>(args[0]));
        state.brush_flags=std::get<std::int32_t>(args[1]);state.brush_name=args[2];
        if(state.brush_flags==0){state.brush_flags=2;state.brush_name=NilString{};}
        return std::int32_t{0};
    }
    if(name=="$graphabc_set_pen_width"){state.pen_width=static_cast<float>(std::get<std::int32_t>(args[0]));return std::int32_t{0};}
    if(name=="$graphabc_set_smoothing"){state.smoothing=std::get<bool>(args[0]);return std::int32_t{0};}
    if(name=="$graphabc_move_to" || name=="$graphabc_move_rel"){
        const auto x=std::get<std::int32_t>(args[0]),y=std::get<std::int32_t>(args[1]);
        if(name=="$graphabc_move_to"){state.pen_x=x;state.pen_y=y;}
        else{state.pen_x=std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(state.pen_x)+std::bit_cast<std::uint32_t>(x));
            state.pen_y=std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(state.pen_y)+std::bit_cast<std::uint32_t>(y));}
        return std::int32_t{0};
    }
    if(name=="$graphabc_close"){
        if(state.initialized && options.graph){GraphCommand close{GraphCommand::Kind::close};close.surface=GraphSurface::abc;options.graph(close,at);}
        return std::int32_t{0};
    }
    initialize_graphabc(options,state,at);
    for(const auto& action:graphabc_window_actions){
        if(name!=action.builtin)continue;
        GraphCommand command{};command.kind=action.kind;command.surface=GraphSurface::abc;
        options.graph(command,at);
        return std::int32_t{0};
    }
    if(name=="$graphabc_resize"){
        const auto width=std::get<std::int32_t>(args[0]),height=std::get<std::int32_t>(args[1]);
        check_view_size(width,height,at);
        GraphCommand resize{GraphCommand::Kind::resize};resize.surface=GraphSurface::abc;
        resize.x=width;resize.y=height;
        options.graph(resize,at);
        state.width=width;state.height=height;
        return std::int32_t{0};
    }
    if(name=="$graphabc_flood_fill"){
        const auto x=std::get<std::int32_t>(args[0]),y=std::get<std::int32_t>(args[1]);
        if(x<0 || y<0 || x>=state.screen_width || y>=state.screen_height)
            throw Error("E_BOUNDS",at,"GraphABC fill point is outside the screen buffer",
                "Точка заливки GraphABC находится вне экранного буфера");
        GraphCommand command{GraphCommand::Kind::flood_fill};command.surface=GraphSurface::abc;
        command.x=x;command.y=y;command.argb=std::bit_cast<std::uint32_t>(std::get<std::int32_t>(args[2]));
        options.graph(command,at);return std::int32_t{0};
    }
    if(name=="$graphabc_rectangle" || name=="$graphabc_ellipse" || name=="$graphabc_circle"){
        if(name=="$graphabc_rectangle"){
            const auto x1=std::get<std::int32_t>(args[0]),y1=std::get<std::int32_t>(args[1]);
            const auto x2=std::get<std::int32_t>(args[2]),y2=std::get<std::int32_t>(args[3]);
            const auto left=std::min(x1,x2),top=std::min(y1,y2);
            const auto right=std::max(x1,x2),bottom=std::max(y1,y2);
            const std::array<Value,4> fill_args{left,top,
                std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(right)-1U),
                std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(bottom)-1U)};
            invoke_graphabc("$graphabc_fill_rectangle",fill_args,options,state,at);
            invoke_graphabc("$graphabc_draw_rectangle",args,options,state,at);
        }else{
            invoke_graphabc(name=="$graphabc_circle" ? "$graphabc_fill_circle" : "$graphabc_fill_ellipse",args,options,state,at);
            invoke_graphabc(name=="$graphabc_circle" ? "$graphabc_draw_circle" : "$graphabc_draw_ellipse",args,options,state,at);
        }
        return std::int32_t{0};
    }
    if(name=="$graphabc_pie"){
        invoke_graphabc("$graphabc_fill_pie",args,options,state,at);
        invoke_graphabc("$graphabc_draw_pie",args,options,state,at);
        return std::int32_t{0};
    }
    if(name=="$graphabc_round_rect"){
        invoke_graphabc("$graphabc_fill_round_rect",args,options,state,at);
        invoke_graphabc("$graphabc_draw_round_rect",args,options,state,at);
        return std::int32_t{0};
    }
    if(name=="$graphabc_draw_round_rect" || name=="$graphabc_fill_round_rect"){
        const auto w=std::get<std::int32_t>(args[4]),h=std::get<std::int32_t>(args[5]);
        if(w<=0 || h<=0)
            throw Error("E_ARGUMENT",at,"Rounded rectangle corner dimensions must be positive",
                "Размеры скругления прямоугольника должны быть положительными");
        const auto x1=std::get<std::int32_t>(args[0]),y1=std::get<std::int32_t>(args[1]);
        const auto x2=std::get<std::int32_t>(args[2]),y2=std::get<std::int32_t>(args[3]);
        const auto fill=name=="$graphabc_fill_round_rect";
        GraphCommand command{GraphCommand::Kind::rounded_rectangle};command.surface=GraphSurface::abc;
        command.x=std::min(x1,x2);command.y=std::min(y1,y2);
        command.a=std::max(x1,x2);command.b=std::max(y1,y2);
        command.corner_width=w;command.corner_height=h;
        command.stroke=!fill;command.fill=fill;
        if(fill)command.fill_argb=state.brush_argb;
        else{command.stroke_argb=state.pen_argb;command.argb=state.pen_argb;command.width=state.pen_width;}
        command.antialias=state.smoothing;options.graph(command,at);return std::int32_t{0};
    }
    if(name=="$graphabc_arc" || name=="$graphabc_fill_pie" || name=="$graphabc_draw_pie"){
        const auto wrap=[](std::uint32_t value){return std::bit_cast<std::int32_t>(value);};
        auto first=wrap(360U-std::bit_cast<std::uint32_t>(std::get<std::int32_t>(args[3])));
        auto last=wrap(360U-std::bit_cast<std::uint32_t>(std::get<std::int32_t>(args[4])));
        if(last<first)std::swap(first,last);
        const auto sweep=wrap(std::bit_cast<std::uint32_t>(last)-std::bit_cast<std::uint32_t>(first));
        const auto fill=name=="$graphabc_fill_pie";
        GraphCommand command{fill || name=="$graphabc_draw_pie" ? GraphCommand::Kind::sector : GraphCommand::Kind::arc};
        command.surface=GraphSurface::abc;
        command.x=std::get<std::int32_t>(args[0]);command.y=std::get<std::int32_t>(args[1]);
        command.a=command.b=std::get<std::int32_t>(args[2]);
        command.start_angle=360.0-double(last);command.sweep_angle=sweep;
        command.stroke=!fill;command.fill=fill;
        if(fill)command.fill_argb=state.brush_argb;
        else{command.stroke_argb=state.pen_argb;command.argb=state.pen_argb;command.width=state.pen_width;
            command.round_cap=name=="$graphabc_arc";}
        command.antialias=state.smoothing;options.graph(command,at);return std::int32_t{0};
    }
    if(name=="$graphabc_set_caption"){
        const auto& text=string_text(args[0]);const auto end=text.find(u'\0');
        state.caption=text.substr(0,end);
        GraphCommand command{GraphCommand::Kind::caption};command.surface=GraphSurface::abc;command.text=state.caption;
        options.graph(command,at);return std::int32_t{0};
    }
    if(name=="$graphabc_screen_width")return state.screen_width;
    if(name=="$graphabc_screen_height")return state.screen_height;
    if(name=="$graphabc_line_to_pen" || name=="$graphabc_line_to_color"
        || name=="$graphabc_line_rel_pen" || name=="$graphabc_line_rel_color"){
        const bool relative=name=="$graphabc_line_rel_pen" || name=="$graphabc_line_rel_color";
        const bool explicit_color=name=="$graphabc_line_to_color" || name=="$graphabc_line_rel_color";
        auto x=std::get<std::int32_t>(args[0]),y=std::get<std::int32_t>(args[1]);
        if(relative){
            x=std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(state.pen_x)+std::bit_cast<std::uint32_t>(x));
            y=std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(state.pen_y)+std::bit_cast<std::uint32_t>(y));
        }
        GraphCommand line{GraphCommand::Kind::line};line.surface=GraphSurface::abc;
        line.x=state.pen_x;line.y=state.pen_y;line.a=x;line.b=y;
        line.stroke_argb=explicit_color ? std::bit_cast<std::uint32_t>(std::get<std::int32_t>(args[2])) : state.pen_argb;
        line.argb=line.stroke_argb;line.width=explicit_color ? 1 : state.pen_width;
        line.antialias=state.smoothing;
        options.graph(line,at);
        state.pen_x=x;state.pen_y=y;
        return std::int32_t{0};
    }
    if(name=="$graphabc_line_pen" || name=="$graphabc_line_color"){
        const bool explicit_color=name=="$graphabc_line_color";
        GraphCommand line{GraphCommand::Kind::line};line.surface=GraphSurface::abc;
        line.x=std::get<std::int32_t>(args[0]);line.y=std::get<std::int32_t>(args[1]);
        line.a=std::get<std::int32_t>(args[2]);line.b=std::get<std::int32_t>(args[3]);
        line.stroke_argb=explicit_color ? std::bit_cast<std::uint32_t>(std::get<std::int32_t>(args[4])) : state.pen_argb;
        line.argb=line.stroke_argb;line.width=explicit_color ? 1 : state.pen_width;
        line.antialias=state.smoothing;options.graph(line,at);
        return std::int32_t{0};
    }
    if(name=="$graphabc_draw_rectangle"){
        const auto x1=std::get<std::int32_t>(args[0]),y1=std::get<std::int32_t>(args[1]);
        const auto x2=std::get<std::int32_t>(args[2]),y2=std::get<std::int32_t>(args[3]);
        const auto left=std::min(x1,x2),top=std::min(y1,y2);
        const auto right=std::max(x1,x2),bottom=std::max(y1,y2);
        GraphCommand rectangle{GraphCommand::Kind::rectangle};rectangle.surface=GraphSurface::abc;
        rectangle.x=left;rectangle.y=top;
        rectangle.a=std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(right)-std::bit_cast<std::uint32_t>(left)-1U);
        rectangle.b=std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(bottom)-std::bit_cast<std::uint32_t>(top)-1U);
        rectangle.stroke_argb=state.pen_argb;rectangle.argb=state.pen_argb;
        rectangle.width=state.pen_width;rectangle.antialias=state.smoothing;
        options.graph(rectangle,at);return std::int32_t{0};
    }
    if(name=="$graphabc_fill_rectangle"){
        const auto x1=std::get<std::int32_t>(args[0]),y1=std::get<std::int32_t>(args[1]);
        const auto x2=std::get<std::int32_t>(args[2]),y2=std::get<std::int32_t>(args[3]);
        const auto left=std::min(x1,x2),top=std::min(y1,y2);
        const auto right=std::max(x1,x2),bottom=std::max(y1,y2);
        GraphCommand rectangle{GraphCommand::Kind::rectangle};rectangle.surface=GraphSurface::abc;
        rectangle.x=left;rectangle.y=top;
        rectangle.a=std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(right)-std::bit_cast<std::uint32_t>(left));
        rectangle.b=std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(bottom)-std::bit_cast<std::uint32_t>(top));
        rectangle.stroke=false;rectangle.fill=true;rectangle.fill_argb=state.brush_argb;
        rectangle.antialias=false;options.graph(rectangle,at);return std::int32_t{0};
    }
    if(name=="$graphabc_draw_ellipse" || name=="$graphabc_draw_circle"
        || name=="$graphabc_fill_ellipse" || name=="$graphabc_fill_circle"){
        const auto wrap=[](std::uint32_t value){return std::bit_cast<std::int32_t>(value);};
        const auto x=std::get<std::int32_t>(args[0]),y=std::get<std::int32_t>(args[1]);
        const auto circle=name=="$graphabc_draw_circle" || name=="$graphabc_fill_circle";
        const auto fill=name=="$graphabc_fill_ellipse" || name=="$graphabc_fill_circle";
        const auto radius=circle ? std::get<std::int32_t>(args[2]) : 0;
        const auto x1=circle ? wrap(std::bit_cast<std::uint32_t>(x)-std::bit_cast<std::uint32_t>(radius)) : x;
        const auto y1=circle ? wrap(std::bit_cast<std::uint32_t>(y)-std::bit_cast<std::uint32_t>(radius)) : y;
        const auto x2=circle ? wrap(std::bit_cast<std::uint32_t>(x)+std::bit_cast<std::uint32_t>(radius)+1U)
            : std::get<std::int32_t>(args[2]);
        const auto y2=circle ? wrap(std::bit_cast<std::uint32_t>(y)+std::bit_cast<std::uint32_t>(radius)+1U)
            : std::get<std::int32_t>(args[3]);
        const auto left=std::min(x1,x2),top=std::min(y1,y2);
        const auto right=std::max(x1,x2),bottom=std::max(y1,y2);
        const auto width=wrap(std::bit_cast<std::uint32_t>(right)-std::bit_cast<std::uint32_t>(left)-1U);
        const auto height=wrap(std::bit_cast<std::uint32_t>(bottom)-std::bit_cast<std::uint32_t>(top)-1U);
        GraphCommand ellipse{GraphCommand::Kind::ellipse};ellipse.surface=GraphSurface::abc;
        ellipse.x=double(left)+double(width)/2;ellipse.y=double(top)+double(height)/2;
        ellipse.a=double(width)/2;ellipse.b=double(height)/2;
        ellipse.stroke=!fill;ellipse.fill=fill;
        if(fill)ellipse.fill_argb=state.brush_argb;
        else{ellipse.stroke_argb=state.pen_argb;ellipse.argb=state.pen_argb;ellipse.width=state.pen_width;}
        ellipse.antialias=state.smoothing;
        options.graph(ellipse,at);return std::int32_t{0};
    }
    GraphCommand command{GraphCommand::Kind::pixel_cells};command.surface=GraphSurface::abc;
    if(name=="$graphabc_set_pixel" || name=="$graphabc_get_pixel"){
        const auto x=std::get<std::int32_t>(args[0]),y=std::get<std::int32_t>(args[1]);
        const bool bad_x=x<0 || x>=state.screen_width,bad_y=y<0 || y>=state.screen_height;
        if(name=="$graphabc_set_pixel"){
            if(bad_x || bad_y)return std::int32_t{0};
            const std::array<std::uint32_t,1> pixel{std::bit_cast<std::uint32_t>(std::get<std::int32_t>(args[2]))};
            command.x=x;command.y=y;command.a=command.b=1;command.pixels=pixel;options.graph(command,at);return std::int32_t{0};
        }
        if(bad_x || bad_y){
            const auto axis=bad_x ? "x" : "y";
            throw Error("E_BOUNDS",at,std::string("Parameter must be positive and < ")+(bad_x ? "Width" : "Height")+".\nParameter name: "+axis,
                std::string("Параметр должен быть положительным и меньше ")+(bad_x ? "ширины" : "высоты")+".\nИмя параметра: "+axis);
        }
        if(!options.graph_pixel)throw Error("E_GRAPHICS",at,"GraphABC pixel reading requires a graphical host","Для чтения пикселей GraphABC нужна графическая среда");
        command.kind=GraphCommand::Kind::read_pixel;command.x=x;command.y=y;
        return std::bit_cast<std::int32_t>(options.graph_pixel(command,at));
    }
    if(name=="$graphabc_clear"){
        command.kind=GraphCommand::Kind::rectangle;command.a=state.width;command.b=state.height;
        command.stroke=false;command.fill=true;command.fill_argb=std::bit_cast<std::uint32_t>(std::get<std::int32_t>(args[0]));
        options.graph(command,at);return std::int32_t{0};
    }
    if(name=="$graphabc_save" || name=="$graphabc_load" || name=="$graphabc_tile"){
        const auto& text=string_text(args[0]);
        if(std::holds_alternative<NilString>(args[0]) || text.empty() || text.find(u'\0')!=std::u16string::npos)
            throw Error("E_ARGUMENT",at,"GraphABC image filename must be nonempty and contain no null characters",
                "Имя файла изображения GraphABC должно быть непустым и не содержать нулевых символов");
        command.text=text;
        if(name=="$graphabc_save"){
            command.kind=GraphCommand::Kind::save;options.graph(command,at);return std::int32_t{0};
        }
        if(!options.graph_window_image)
            throw Error("E_GRAPHICS",at,"GraphABC image loading requires a graphical host","Для загрузки изображений GraphABC нужна графическая среда");
        command.kind=GraphCommand::Kind::image;command.fill=name=="$graphabc_tile";command.stroke=false;
        const auto size=options.graph_window_image(command,at);
        check_view_size(size.width,size.height,at);
        if(!command.fill){state.width=size.width;state.height=size.height;}
        return std::int32_t{0};
    }
    throw runtime_error(RuntimeError::invalid_bytecode,at);
}
}
