#pragma once
#include "hir.hpp"
#include <map>
#include <string_view>
namespace abc {
bool is_metrics_regression_name(std::string_view);
std::map<std::string,std::size_t> make_metrics_regression_binding(hir::Module&,Type vector,Type reals,SourceLocation);
}
