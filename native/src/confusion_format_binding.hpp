#pragma once
#include "confusion_binding.hpp"
namespace abc {
void append_confusion_format_binding(hir::Module&,ClassLibraryBinding&,ConfusionLibraryTypes,std::size_t,SourceLocation);
}
