#include "array_operations.hpp"
#include "drawing_point.hpp"
#include "equality.hpp"
#include "value_hash.hpp"
#include <algorithm>
#include <array>

namespace abc {
namespace {
void require(const std::shared_ptr<Aggregate>& source,SourceLocation location) {
    if (!source || source->nil) throw runtime_error(RuntimeError::nil_reference,location);
}
void work(Values& values,std::uint64_t& used,const ExecutionOptions& options) {
    if (used>=options.instruction_limit) throw runtime_error(RuntimeError::instruction_limit,values.location);
    if ((used&255U)==0 && options.cancelled && options.cancelled()) throw runtime_error(RuntimeError::cancelled,values.location);
    ++used;
}
}
bool array_operation_signature_valid(const Program& program,Type array,Type result,ArrayOperation method) {
    if(method==ArrayOperation::plot_line || method==ArrayOperation::plot_markers || method==ArrayOperation::plot_change){
        if(result!=(method==ArrayOperation::plot_change ? Type::unit : Type::int64) || !compound(array))return false;
        const auto& input=type_info(program,array);
        return input.kind==CompoundKind::array && input.rank==1 && input.element==Type::real;
    }
    if(method==ArrayOperation::graph_pixels){
        if(result!=Type::unit || !compound(array))return false;
        const auto& input=type_info(program,array);
        if(!compound(input.element))return false;
        const auto& color=type_info(program,input.element);
        if(color.kind!=CompoundKind::record || color.name!="$graphwpf_color" || color.fields.size()!=4 ||
            !std::all_of(color.fields.begin(),color.fields.end(),[](const auto& field){return field.type==Type::byte;}))
            return false;
        if(input.kind==CompoundKind::callable)
            return input.parameters.size()==2 && std::all_of(input.parameters.begin(),input.parameters.end(),
                [](const auto& parameter){return parameter.type==Type::integer && !parameter.by_reference;});
        return input.kind==CompoundKind::array && input.rank==2;
    }
    if(method==ArrayOperation::graphabc_path){
        if(result!=Type::unit || !compound(array))return false;
        const auto& input=type_info(program,array);
        if(input.kind!=CompoundKind::array || input.rank!=1 || !compound(input.element))return false;
        const auto& element=type_info(program,input.element);
        return drawing_point_type(element) || (element.kind==CompoundKind::tuple && element.fields.size()==2
            && element.fields[0].type==Type::integer && element.fields[1].type==Type::integer);
    }
    if(method==ArrayOperation::graph_path){
        if(result!=Type::unit || !compound(array))return false;
        const auto& input=type_info(program,array);
        if(input.kind!=CompoundKind::array || input.rank!=1 || !compound(input.element))return false;
        const auto is_point=[&](Type type){
            if(!compound(type))return false;
            const auto& point=type_info(program,type);
            return point.kind==CompoundKind::record && point.name=="$graphwpf_point" &&
                point.fields.size()==2 && point.fields[0].type==Type::real && point.fields[1].type==Type::real;
        };
        const auto& element=type_info(program,input.element);
        if(element.kind==CompoundKind::tuple)
            return element.fields.size()==2 && is_point(element.fields[0].type) && is_point(element.fields[1].type);
        return is_point(input.element);
    }
    if(ml_label_operation(method))return ml_label_signature(program,array,result,method);
    if (static_cast<unsigned>(method)>static_cast<unsigned>(ArrayOperation::last_range) || !compound(array)) return false;
    const auto& input=type_info(program,array);
    const auto rank=method==ArrayOperation::fill_array || method==ArrayOperation::equal_array || method>=ArrayOperation::index ? 1U : 2U;
    if (input.kind!=CompoundKind::array || input.rank!=rank) return false;
    if (method>=ArrayOperation::index)return result==Type::integer;
    if (method==ArrayOperation::equal_array || method==ArrayOperation::equal_matrix) return result==Type::boolean;
    if (method!=ArrayOperation::size) return result==array;
    if (!compound(result)) return false;
    const auto& tuple=type_info(program,result);
    return tuple.kind==CompoundKind::tuple && tuple.fields.size()==2
        && tuple.fields[0].type==Type::integer && tuple.fields[1].type==Type::integer;
}
Value array_operation(Values& values,Type array,Type result_type,ArrayOperation method,std::span<const Value> arguments,const ExecutionOptions& options) {
    if(ml_label_operation(method))return ml_label_invoke(values,array,result_type,method,arguments,options);
    std::uint64_t used=0;
    if (method==ArrayOperation::fill_array || method==ArrayOperation::fill_matrix) {
        const bool matrix=method==ArrayOperation::fill_matrix;
        const auto count=std::get<std::int32_t>(arguments[0]);
        if (!matrix && count<0) throw runtime_error(RuntimeError::array_length,values.location);
        auto result=matrix ? values.matrix(array,count,std::get<std::int32_t>(arguments[1])) : values.array(array,static_cast<std::size_t>(count));
        const auto& value=arguments[matrix ? 2 : 1];
        for (const auto& cell:result->items) { work(values,used,options); values.write(cell,value); }
        return result;
    }
    const auto source=std::get<std::shared_ptr<Aggregate>>(arguments[0]);
    if (method==ArrayOperation::equal_array || method==ArrayOperation::equal_matrix) {
        const auto other=std::get<std::shared_ptr<Aggregate>>(arguments[1]);
        const bool a=!source || source->nil,b=!other || other->nil;
        if (method==ArrayOperation::equal_matrix && source==other) return true;
        if (a || b) return a==b;
        if (method==ArrayOperation::equal_matrix && (source->rows!=other->rows || source->columns!=other->columns)) return false;
        if (source->items.size()!=other->items.size()) return false;
        // ArrEqual has no identity shortcut: it still visits a shared array.
        ValueHashWork equality_work{values,options};
        const auto element=type_info(values.program,array).element;
        const bool record=compound(element) && type_info(values.program,element).kind==CompoundKind::record;
        for (std::size_t i=0;i<source->items.size();++i) {
            work(values,used,options);
            const auto& left=source->items[i]->value;const auto& right=other->items[i]->value;
            if(method==ArrayOperation::equal_array){
                const bool missing=equality_nil(left),other_missing=equality_nil(right);
                if(missing || other_missing){if(missing!=other_missing)return false;continue;}
                // Generic Pascal equality uses Object.Equals: shared reference
                // elements bypass overrides; raw value records are boxed copies.
                if(!record && std::holds_alternative<std::shared_ptr<Aggregate>>(left) && values.equal(left,right))continue;
                if(record){if(!value_equal(equality_work,values.copy(left),values.copy(right)))return false;}
                else if(!value_equal(equality_work,left,right))return false;
            }else if(!values.equal(left,right))return false;
        }
        return true;
    }
    require(source,values.location);
    if(method>=ArrayOperation::index){
        const bool last=method>=ArrayOperation::last;const bool from=method==ArrayOperation::index_from || method==ArrayOperation::last_from;const bool range=method==ArrayOperation::index_range || method==ArrayOperation::last_range;
        const auto size=static_cast<std::int32_t>(source->items.size());const auto start=from || range ? std::get<std::int32_t>(arguments[2]) : last ? size-1 : 0;
        if(last && !size){if(start!=-1 && start!=0)throw runtime_error(RuntimeError::array_search_index,values.location);if(range && std::get<std::int32_t>(arguments[3])!=0)throw runtime_error(RuntimeError::array_search_count,values.location);return std::int32_t{-1};}
        if(start<0 || (last ? start>=size : start>size))throw runtime_error(RuntimeError::array_search_index,values.location);
        const auto count=range ? std::get<std::int32_t>(arguments[3]) : last ? start+1 : size-start;
        if(count<0 || (last ? count>start+1 : count>size-start))throw runtime_error(RuntimeError::array_search_count,values.location);
        return equality_index(values,type_info(values.program,array).element,source->items,arguments[1],start,count,last,options);
    }
    if (method==ArrayOperation::size) {
        auto result=std::make_shared<Aggregate>(); result->type=result_type;
        result->items.push_back(values.cell(Type::integer,static_cast<std::int32_t>(source->rows)));
        result->items.push_back(values.cell(Type::integer,static_cast<std::int32_t>(source->columns)));
        return result;
    }
    auto result=values.matrix(array,static_cast<std::int32_t>(source->columns),static_cast<std::int32_t>(source->rows));
    if (!source->rows || !source->columns) return result;
    for (std::size_t row=0;row<result->rows;++row) for (std::size_t column=0;column<result->columns;++column) {
        work(values,used,options); values.write(result->items[row*result->columns+column],source->items[column*source->columns+row]->value);
    }
    return result;
}
}
