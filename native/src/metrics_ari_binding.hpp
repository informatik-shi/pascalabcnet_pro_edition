#pragma once
#include "hir.hpp"
namespace abc {
std::size_t make_adjusted_rand_binding(hir::Module&,Type indices,Type matrix,SourceLocation);
}
