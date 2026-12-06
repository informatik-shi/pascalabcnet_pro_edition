#pragma once
#include "abc/core.hpp"

namespace abc {
void ensure_qt_application(SourceLocation location,std::string_view feature="ShowMessage");
void show_qt_message(std::u16string_view text,std::u16string_view title,SourceLocation location);
}
