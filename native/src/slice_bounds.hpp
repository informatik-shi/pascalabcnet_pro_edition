#pragma once
#include "abc/core.hpp"
#include <bit>

namespace abc::slices {
inline std::int32_t first(std::int32_t length,std::int32_t step){
    return step>0 ? 0 : std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(length)-1U);
}
inline std::int32_t last(std::int32_t length,std::int32_t step){return step>0 ? length : -1;}
inline void validate(std::int32_t situation,std::int32_t length,std::int32_t from,std::int32_t to,std::int32_t step,SourceLocation location){
    if(!step)throw Error("E_ARGUMENT",location,"The step parameter must be not equal to 0","Параметр step не может быть равен 0");
    const auto end=std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(length)-1U);
    if((situation==0 || situation==2) && (from<0 || from>end))
        throw Error("E_ARGUMENT",location,"The from parameter out of bounds","Параметр from за пределами диапазона");
    if((situation==0 || situation==1) && (to< -1 || to>length))
        throw Error("E_ARGUMENT",location,"The to parameter out of bounds","Параметр to за пределами диапазона");
}
inline std::int32_t count(std::int32_t from,std::int32_t to,std::int32_t step,SourceLocation location){
    if(!step)throw Error("E_ARGUMENT",location,"The step parameter must be not equal to 0","Параметр step не может быть равен 0");
    const auto a=static_cast<std::uint32_t>(from),b=static_cast<std::uint32_t>(to);
    const auto width=std::bit_cast<std::int32_t>(step>0 ? b-a : a-b);
    const auto divisor=step>0 ? static_cast<std::int64_t>(step) : -static_cast<std::int64_t>(step);
    return width<=0 ? 0 : static_cast<std::int32_t>((width-1)/divisor+1);
}
}
