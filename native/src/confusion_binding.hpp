#pragma once
#include "vector_binding.hpp"
namespace abc {
inline constexpr std::string_view confusion_class_name="$metricsabc_confusionmatrix";
struct ConfusionLibraryTypes {Type matrix,indices,strings,dictionary,builder,normalization,data,real_matrix;std::size_t data_routine;};
ClassLibraryBinding make_confusion_binding(hir::Module&,Type,ConfusionLibraryTypes,SourceLocation);
}
