#include "string_slice_assignment.hpp"
#include "big_integer_runtime.hpp"
#include "slice_bounds.hpp"
#include <bit>

namespace abc {
std::optional<Value> string_slice_assignment(std::span<const Value> arguments,SourceLocation location,
    const ExecutionOptions& options,const std::shared_ptr<Cell>& target){
    if(arguments.size()!=7 || (target && target->type!=Type::string))throw runtime_error(RuntimeError::invalid_bytecode,location);
    if(std::holds_alternative<NilString>(arguments[0]))throw Error("E_ARGUMENT",location,
        "String slice source cannot be nil","Строка для присваивания среза не может быть nil");
    const auto& original=string_text(arguments[0]);
    const auto situation=std::get<std::int32_t>(arguments[2]),step=std::get<std::int32_t>(arguments[5]);
    const auto base=static_cast<std::uint32_t>(std::get<std::int32_t>(arguments[6]));
    auto from=std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(std::get<std::int32_t>(arguments[3]))-base);
    auto to=std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(std::get<std::int32_t>(arguments[4]))-base);
    const auto length=static_cast<std::int32_t>(original.size());
    slices::validate(situation,length,from,to,step,location);
    if(situation==1 || situation==3)from=slices::first(length,step);
    if(situation==2 || situation==3)to=slices::last(length,step);
    const auto count=slices::count(from,to,step,location);
    if(std::holds_alternative<NilString>(arguments[1]))throw runtime_error(RuntimeError::nil_reference,location);
    const auto& right=string_text(arguments[1]);
    if(static_cast<std::size_t>(count)!=right.size())throw Error("E_ARGUMENT",location,
        "Slice size and assigned expression size must be equal","Размеры среза и присваиваемого выражения должны быть равны");
    if(!count)return {};
    big_work(original.size()+static_cast<std::size_t>(count),location,options);
    auto result=std::u16string(original);std::int64_t at=from;
    for(std::int32_t i=0;i<count;++i){
        if((i&255)==0 && options.cancelled && options.cancelled())throw runtime_error(RuntimeError::cancelled,location);
        if(at<0 || static_cast<std::size_t>(at)>=result.size()){
            // Unrecognized situations bypass source bounds validation. Preserve
            // its earlier character writes, but never access native memory out of range.
            if(target && i)target->value=result;
            throw runtime_error(RuntimeError::index_bounds,location);
        }
        result[static_cast<std::size_t>(at)]=right[static_cast<std::size_t>(i)];at+=step;
    }
    return result;
}
}
