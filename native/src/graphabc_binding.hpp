#pragma once
#include "hir.hpp"

namespace abc {
std::size_t add_graphabc_routine(hir::Module&,Type color,std::string name,bool clear_color,
    std::size_t pack_color,std::size_t unpack_color,SourceLocation);
}
