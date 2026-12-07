#pragma once
#include "abc/core.hpp"
#include <span>

namespace abc {
struct GraphABCState {
    bool initialized=false;
    std::int32_t width=640,height=480,screen_width=0,screen_height=0;
    std::u16string caption=u"GraphABC.NET";
};
Value invoke_graphabc(std::string_view,std::span<const Value>,const ExecutionOptions&,GraphABCState&,SourceLocation);
}
