#pragma once
#include "hir.hpp"

namespace abc {
std::size_t add_drawing_color_factory(hir::Module&,Type color,std::size_t argb_constructor,unsigned arity,SourceLocation);
}
