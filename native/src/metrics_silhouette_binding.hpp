#pragma once
#include "hir.hpp"
#include <map>
namespace abc {
struct MetricsSilhouetteTypes {Type matrix,vector,indices,reals,data;std::size_t vector_constructor;};
std::map<std::string,std::size_t> make_metrics_silhouette_binding(hir::Module&,MetricsSilhouetteTypes,SourceLocation);
}
