#pragma once
#include "runtime_values.hpp"
#include "ml_labels.hpp"
#include <span>

namespace abc {
inline std::vector<Type> array_operation_parameters(const Program& program,Type array,ArrayOperation method) {
    if(method==ArrayOperation::graph_path)return {array,Type::int64,Type::integer};
    if(method==ArrayOperation::graphabc_path)return {array,Type::integer};
    if(method==ArrayOperation::graph_pixels){
        if(type_info(program,array).kind==CompoundKind::callable)
            return {Type::real,Type::real,Type::integer,Type::integer,array};
        return {Type::real,Type::real,array,Type::integer,Type::integer,Type::integer,Type::integer,Type::boolean,Type::boolean};
    }
    if(method==ArrayOperation::plot_line)return {array,array,Type::int64,Type::int64};
    if(method==ArrayOperation::plot_markers)return {array,array,Type::int64,Type::int64,Type::integer,Type::real};
    if(method==ArrayOperation::plot_change)return {array,array,Type::int64,Type::integer};
    if(ml_label_operation(method))return ml_label_parameters(program,array,method);
    const auto element=type_info(program,array).element;
    if(method>=ArrayOperation::index){std::vector<Type> result{array,element};if(method==ArrayOperation::index_from || method==ArrayOperation::index_range || method==ArrayOperation::last_from || method==ArrayOperation::last_range)result.push_back(Type::integer);if(method==ArrayOperation::index_range || method==ArrayOperation::last_range)result.push_back(Type::integer);return result;}
    if (method==ArrayOperation::fill_array) return {Type::integer,element};
    if (method==ArrayOperation::fill_matrix) return {Type::integer,Type::integer,element};
    if (method==ArrayOperation::equal_array || method==ArrayOperation::equal_matrix) return {array,array};
    return {array};
}
bool array_operation_signature_valid(const Program& program,Type array,Type result,ArrayOperation method);
Value array_operation(Values& values,Type array,Type result,ArrayOperation method,std::span<const Value> arguments,const ExecutionOptions& options);
}
