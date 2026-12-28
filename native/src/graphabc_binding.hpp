#pragma once
#include "hir.hpp"

namespace abc {
std::size_t add_graphabc_routine(hir::Module&,Type color,Type point,std::string name,bool color_argument,bool point_arguments,
    std::size_t pack_color,std::size_t unpack_color,SourceLocation);
}
