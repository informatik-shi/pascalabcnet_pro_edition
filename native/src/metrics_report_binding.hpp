#pragma once
#include "hir.hpp"
#include <array>
namespace abc {
struct MetricsReportTypes {
    Type confusion,indices,strings,values,builder,averaging;
    std::size_t constructor,class_count,class_name,precision,recall,f1,tp,fn;
    std::array<std::size_t,3> averaged;
};
std::size_t make_metrics_report_binding(hir::Module&,MetricsReportTypes,SourceLocation);
}
