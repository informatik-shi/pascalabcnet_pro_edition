#pragma once
#include "vector_binding.hpp"
namespace abc {
inline constexpr std::string_view matrix_class_name="$linearalgebraml_matrix";
struct MatrixLibraryTypes {Type matrix,reals,vector,vectors,jagged_reals,jagged_integers,indices_sequence,eigen_result,pca_result;std::size_t vector_length_constructor;};
ClassLibraryBinding make_matrix_binding(hir::Module&,Type owner,MatrixLibraryTypes,SourceLocation);
}
