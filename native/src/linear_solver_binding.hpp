#pragma once
#include "hir.hpp"
#include <map>
namespace abc {
struct LinearSolverTypes {
    Type matrix,vector,reals,matrix_data;
    std::size_t matrix_constructor,vector_constructor,transpose,is_symmetric;
};
std::map<std::string,std::size_t> make_linear_solver_binding(hir::Module&,LinearSolverTypes,SourceLocation);
}
