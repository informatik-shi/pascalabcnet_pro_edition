#include "graphabc_runtime.hpp"
#include "abc/graph_command.hpp"
#include "runtime_values.hpp"
#include <array>
#include <bit>

namespace abc {
namespace {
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
Value invoke_graphabc(std::string_view name,std::span<const Value> args,const ExecutionOptions& options,GraphABCState& state,SourceLocation at){
    if(name=="$graphabc_width")return state.width;
    if(name=="$graphabc_height")return state.height;
    if(name=="$graphabc_caption")return state.caption;
    if(name=="$graphabc_close"){
        if(state.initialized && options.graph){GraphCommand close{GraphCommand::Kind::close};close.surface=GraphSurface::abc;options.graph(close,at);}
        return std::int32_t{0};
    }
    initialize_graphabc(options,state,at);
    if(name=="$graphabc_set_caption"){
        const auto& text=string_text(args[0]);const auto end=text.find(u'\0');
        state.caption=text.substr(0,end);
        GraphCommand command{GraphCommand::Kind::caption};command.surface=GraphSurface::abc;command.text=state.caption;
        options.graph(command,at);return std::int32_t{0};
    }
    if(name=="$graphabc_screen_width")return state.screen_width;
    if(name=="$graphabc_screen_height")return state.screen_height;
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
    if(name=="$graphabc_save"){
        const auto& text=string_text(args[0]);
        if(std::holds_alternative<NilString>(args[0]) || text.empty() || text.find(u'\0')!=std::u16string::npos)
            throw Error("E_ARGUMENT",at,"GraphABC image filename must be nonempty and contain no null characters",
                "Имя файла изображения GraphABC должно быть непустым и не содержать нулевых символов");
        command.kind=GraphCommand::Kind::save;command.text=text;options.graph(command,at);return std::int32_t{0};
    }
    throw runtime_error(RuntimeError::invalid_bytecode,at);
}
}
