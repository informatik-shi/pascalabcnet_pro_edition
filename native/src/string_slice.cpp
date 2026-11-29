#include "string_slice.hpp"
#include "big_integer_runtime.hpp"
#include "slice_bounds.hpp"
#include <bit>

namespace abc {
Value string_slice(std::span<const Value> arguments,SourceLocation location,const ExecutionOptions& options){
    if(arguments.size()!=6)throw runtime_error(RuntimeError::invalid_bytecode,location);
    if(std::holds_alternative<NilString>(arguments[0]))throw runtime_error(RuntimeError::nil_reference,location);
    const auto& text=string_text(arguments[0]);
    const auto situation=std::get<std::int32_t>(arguments[1]),step=std::get<std::int32_t>(arguments[4]);
    const auto base=static_cast<std::uint32_t>(std::get<std::int32_t>(arguments[5]));
    auto from=std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(std::get<std::int32_t>(arguments[2]))-base);
    auto to=std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(std::get<std::int32_t>(arguments[3]))-base);
    const auto length=static_cast<std::int32_t>(text.size());
    // PABCSystem uses different diagnostics from the PABCExtensions assignment helper.
    if(!step)throw Error("E_ARGUMENT",location,"Parameter step must not be equal to 0","Параметр step не может быть равен 0");
    if((situation==0 || situation==2) && (from<0 || from>=length))
        throw Error("E_RANGE",location,"Parameter from is out of range","Параметр from вне допустимого диапазона");
    if((situation==0 || situation==1) && (to< -1 || to>length))
        throw Error("E_RANGE",location,"Parameter to is out of range","Параметр to вне допустимого диапазона");
    if(situation==1 || situation==3)from=slices::first(length,step);
    if(situation==2 || situation==3)to=slices::last(length,step);
    const auto count=slices::count(from,to,step,location);
    // The source uses Substring for step=1, which validates even an empty range.
    if(step==1 && (from<0 || from>length || count>length-from))
        throw Error("E_RANGE",location,"String slice substring is out of range","Подстрока среза вне допустимого диапазона");
    if(count>1'048'576)throw runtime_error(RuntimeError::string_limit,location);
    big_work(static_cast<std::uint64_t>(count),location,options);
    if(step==1)return text.substr(static_cast<std::size_t>(from),static_cast<std::size_t>(count));
    std::u16string result;result.reserve(static_cast<std::size_t>(count));std::int64_t at=from;
    for(std::int32_t i=0;i<count;++i){
        if((i&255)==0 && options.cancelled && options.cancelled())throw runtime_error(RuntimeError::cancelled,location);
        if(at<0 || static_cast<std::size_t>(at)>=text.size())throw runtime_error(RuntimeError::index_bounds,location);
        result.push_back(text[static_cast<std::size_t>(at)]);at+=step;
    }
    return result;
}
}
