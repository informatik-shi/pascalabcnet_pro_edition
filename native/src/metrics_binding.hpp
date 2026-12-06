#pragma once
#include "hir.hpp"
#include <map>
#include <string_view>
namespace abc {
bool is_metrics_regression_name(std::string_view);
struct MetricsLibraryTypes {Type vector,reals,indices,roc_result;std::size_t vector_constructor;Type class_matrix,averaging,confusion_data;};
std::map<std::string,std::size_t> make_metrics_regression_binding(hir::Module&,MetricsLibraryTypes,SourceLocation);
}
