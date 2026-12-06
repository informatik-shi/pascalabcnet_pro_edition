#pragma once
#include "hir.hpp"
#include <map>
#include <string_view>
namespace abc {
bool is_linear_solver_name(std::string_view);
struct LinearSolverTypes {
    Type matrix,vector,reals,matrix_data,indices;
    std::size_t matrix_constructor,vector_constructor,transpose,is_symmetric,clone,vector_clone;
};
std::map<std::string,std::size_t> make_linear_solver_binding(hir::Module&,LinearSolverTypes,SourceLocation);
}
