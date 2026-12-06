#pragma once
#include "matrix_binding.hpp"
namespace abc {
std::int32_t matrix_pca_iteration_limit(std::int32_t);
void add_matrix_spectral_binding(hir::Module&,Type,MatrixLibraryTypes,ClassLibraryBinding&,SourceLocation);
}
