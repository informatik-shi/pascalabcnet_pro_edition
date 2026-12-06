#pragma once
#include "metrics_binding.hpp"
namespace abc {
std::map<std::string,std::size_t> make_metrics_multiclass_binding(hir::Module&,MetricsLibraryTypes,SourceLocation);
}
