#pragma once
#include "abc/core.hpp"
#include <span>

namespace abc {
struct Values;
struct GraphABCState {
    bool initialized=false;
    std::int32_t width=640,height=480,screen_width=0,screen_height=0;
    std::u16string caption=u"GraphABC.NET";
    std::uint32_t pen_argb=0xff000000;
    std::int32_t pen_flags=1,pen_x=0,pen_y=0;
    Value pen_name=std::u16string{u"Black"};
    float pen_width=1;
    std::uint32_t brush_argb=0xffffffff;
    std::int32_t brush_flags=1;
    Value brush_name=std::u16string{u"White"};
    bool smoothing=true;
};
Value invoke_graphabc(std::string_view,std::span<const Value>,const ExecutionOptions&,GraphABCState&,SourceLocation);
void invoke_graphabc_path(Values&,std::span<const Value>,const ExecutionOptions&,GraphABCState&);
}
