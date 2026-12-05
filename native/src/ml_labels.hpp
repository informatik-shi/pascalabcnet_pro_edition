#pragma once
#include "abc/core.hpp"
#include <span>
namespace abc {
struct Values;
inline bool ml_label_operation(ArrayOperation method){return method>=ArrayOperation::ml_encode_labels && method<=ArrayOperation::ml_unique_labels;}
inline bool ml_label_reference(ArrayOperation method,std::size_t index){return index==1 && (method==ArrayOperation::ml_encode_labels_classes || method==ArrayOperation::ml_encode_labels_int);}
std::vector<Type> ml_label_parameters(const Program&,Type,ArrayOperation);
bool ml_label_signature(const Program&,Type,Type,ArrayOperation);
Value ml_label_invoke(Values&,Type,Type,ArrayOperation,std::span<const Value>,const ExecutionOptions&);
}
