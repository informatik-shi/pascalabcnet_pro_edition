#pragma once
#include "vector_binding.hpp"
namespace abc {
inline constexpr std::string_view matrix_class_name="$linearalgebraml_matrix";
ClassLibraryBinding make_matrix_binding(hir::Module&,Type owner,Type matrix,Type reals,Type vector,Type vectors,SourceLocation);
}
