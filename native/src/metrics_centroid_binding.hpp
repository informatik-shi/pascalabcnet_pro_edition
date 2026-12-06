#pragma once
#include "hir.hpp"
#include <map>
namespace abc {
struct MetricsCentroidTypes {
    Type matrix, indices, reals, data;
    std::size_t matrix_constructor;
};
std::map<std::string, std::size_t> make_metrics_centroid_binding(hir::Module&, MetricsCentroidTypes,
                                                                 SourceLocation);
} // namespace abc
