#pragma once
#include "abc/core.hpp"
#include <functional>

namespace abc {
struct NumberFormatSettings;
struct Values;
struct Cell;
enum class ObjectTextMode { pascal, width, framework, virtual_to_string };
using RecordTextSupport=std::function<bool(Type)>;
bool object_text_supported(const std::vector<TypeInfo>& types,Type type,const RecordTextSupport& record_text={});
bool object_text_supported(const Program&,Type);
bool collection_element_text_supported(const std::vector<TypeInfo>& types,Type type);
std::u16string object_text(Values&, const Value& value, Type type, SourceLocation location,
    const ExecutionOptions& options,const NumberFormatSettings* settings=nullptr);
std::u16string framework_object_text(Values&,const Value&,Type,const ExecutionOptions&);
Value class_object_to_string(Values&,const Value&,const ExecutionOptions&);
Value object_method_to_string(Values&,const Value&,const ExecutionOptions&);
Value record_cell_to_string(Values&,const std::shared_ptr<Cell>&,const ExecutionOptions&);
std::u16string pad_field(std::u16string text, std::int32_t width, SourceLocation location);
std::u16string format_field(const Value& value, std::int32_t width, std::optional<std::int32_t> digits, SourceLocation location);
} // namespace abc
