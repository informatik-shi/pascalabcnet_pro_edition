#include "graph_runtime.hpp"
#include "abc/core.hpp"
#include "abc/graph_command.hpp"

#include <cmath>

namespace abc {

bool submit_graph_command(std::string_view name, std::span<const Value> arguments,
    const ExecutionOptions& options, SourceLocation location) {
    if(!options.graph)
        throw Error("E_UI",location,"GraphWPF drawing requires the Qt runner",
            "Для рисования GraphWPF нужен запуск через Qt");

    using Kind=GraphCommand::Kind;
    GraphCommand command{Kind::close};
    if(name=="$graph_close"){
        options.graph(command,location);
        return true;
    }
    if(name=="$graph_save" || name=="$graph_caption"){
        command.kind=name=="$graph_save" ? Kind::save : Kind::caption;
        if(const auto text=std::get_if<std::u16string>(&arguments[0])) command.text=*text;
    }else if(name=="$graph_clear"){
        command.kind=Kind::clear;
        command.argb=static_cast<std::uint32_t>(std::get<std::int64_t>(arguments[0]));
    }else{
        const auto coordinate=[&](std::size_t index) {
            const auto value=std::get<double>(arguments[index]);
            if(!std::isfinite(value))
                throw Error("E_RANGE",location,"GraphWPF coordinates must be finite",
                    "Координаты GraphWPF должны быть конечными");
            return value;
        };
        command.x=coordinate(0);
        command.y=coordinate(1);
        if(name=="$graph_resize"){
            command.kind=Kind::resize;
        }else{
            command.kind=name=="$graph_line" ? Kind::line
                : name=="$graph_rectangle" ? Kind::rectangle : Kind::ellipse;
            command.a=coordinate(2);
            command.b=coordinate(3);
            if(command.kind!=Kind::line && (command.a<0 || command.b<0))
                throw Error("E_RANGE",location,"GraphWPF shape dimensions must be nonnegative",
                    "Размеры фигур GraphWPF должны быть неотрицательными");
            command.argb=static_cast<std::uint32_t>(std::get<std::int64_t>(arguments[4]));
            const auto flags=std::get<std::int32_t>(arguments[5]);
            command.stroke=(flags&1)!=0;
            command.fill=(flags&2)!=0;
        }
    }
    options.graph(command,location);
    return false;
}

} // namespace abc
