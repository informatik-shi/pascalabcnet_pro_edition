#include "abc/core.hpp"
#include "../src/single.hpp"
#include <bit>
#include <cmath>
#include <iostream>
#include <limits>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
}
int main(){
    const auto cast=[](double value){return abc::single_number(abc::Value{value},{});};
    constexpr double threshold=0x1.ffffffp+127;
    const auto below=std::nextafter(threshold,0.0);
    check(cast(below)==std::numeric_limits<float>::max(),"Just below overflow midpoint must round to Single.MaxValue");
    check(std::isinf(cast(threshold)) && !std::signbit(cast(threshold)),"Overflow midpoint must round to positive infinity");
    check(cast(-below)==-std::numeric_limits<float>::max(),"Negative below-midpoint must round to Single.MinValue");
    check(std::isinf(cast(-threshold)) && std::signbit(cast(-threshold)),"Negative overflow midpoint must retain its sign");
    check(std::isinf(cast(std::numeric_limits<double>::max())),"Finite Double overflow must cast to infinity");
    check(std::bit_cast<std::uint32_t>(cast(-std::numeric_limits<double>::quiet_NaN()))==0xffc00000U,"Canonical negative NaN sign must survive narrowing");
    const auto nan=std::bit_cast<float>(0xffc12345U);
    check(std::bit_cast<std::uint32_t>(abc::single_number(abc::Value{nan},{}))==0xffc12345U,"Single identity casts must preserve IEEE payloads");
    check(std::signbit(cast(-0.0)),"Single casts must preserve negative zero");
    if(!failures)std::cout<<"IEEE Single casts, exact overflow midpoint, NaN payloads and signed zero checked\n";
    return failures ? 1 : 0;
}
