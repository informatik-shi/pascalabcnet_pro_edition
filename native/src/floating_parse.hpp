#pragma once
#include "abc/core.hpp"
namespace abc {
struct NumberFormatSettings;
Value parse_framework_float(Type,const Value&,const NumberFormatSettings&,SourceLocation);
std::optional<Value> try_framework_float(Type,const Value&,const NumberFormatSettings&,SourceLocation);
}
