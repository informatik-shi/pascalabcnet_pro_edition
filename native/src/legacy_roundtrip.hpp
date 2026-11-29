// Copyright (c) .NET Foundation and Contributors.
// Adapted from CoreCLR v2.1.0 NumberToDouble under the MIT license.
// See licenses/DotNet-Runtime-MIT.txt and
// https://github.com/dotnet/coreclr/blob/v2.1.0/src/classlibnative/bcltype/number.cpp
// This integer-only probe preserves the reference runtime's R-format decision;
// it is not a general text parser and has no CLR dependency.
#pragma once
#include <array>
#include <bit>
#include <cstdint>
#include <string_view>

namespace abc::legacy_number {
inline constexpr std::uint64_t powers[]{
    0xa000000000000000ULL,0xc800000000000000ULL,0xfa00000000000000ULL,
    0x9c40000000000000ULL,0xc350000000000000ULL,0xf424000000000000ULL,
    0x9896800000000000ULL,0xbebc200000000000ULL,0xee6b280000000000ULL,
    0x9502f90000000000ULL,0xba43b74000000000ULL,0xe8d4a51000000000ULL,
    0x9184e72a00000000ULL,0xb5e620f480000000ULL,0xe35fa931a0000000ULL,
    0xcccccccccccccccdULL,0xa3d70a3d70a3d70bULL,0x83126e978d4fdf3cULL,
    0xd1b71758e219652eULL,0xa7c5ac471b478425ULL,0x8637bd05af6c69b7ULL,
    0xd6bf94d5e57a42beULL,0xabcc77118461ceffULL,0x89705f4136b4a599ULL,
    0xdbe6fecebdedd5c2ULL,0xafebff0bcb24ab02ULL,0x8cbccc096f5088cfULL,
    0xe12e13424bb40e18ULL,0xb424dc35095cd813ULL,0x901d7cf73ab0acdcULL
};
inline constexpr int exponents[]{4,7,10,14,17,20,24,27,30,34,37,40,44,47,50};
inline constexpr std::uint64_t powers16[]{
    0x8e1bc9bf04000000ULL,0x9dc5ada82b70b59eULL,0xaf298d050e4395d6ULL,
    0xc2781f49ffcfa6d4ULL,0xd7e77a8f87daf7faULL,0xefb3ab16c59b14a0ULL,
    0x850fadc09923329cULL,0x93ba47c980e98cdeULL,0xa402b9c5a8d3a6e6ULL,
    0xb616a12b7fe617a8ULL,0xca28a291859bbf90ULL,0xe070f78d39275566ULL,
    0xf92e0c3537826140ULL,0x8a5296ffe33cc92cULL,0x9991a6f3d6bf1762ULL,
    0xaa7eebfb9df9de8aULL,0xbd49d14aa79dbc7eULL,0xd226fc195c6a2f88ULL,
    0xe950df20247c83f8ULL,0x81842f29f2cce373ULL,0x8fcac257558ee4e2ULL,
    0xe69594bec44de160ULL,0xcfb11ead453994c3ULL,0xbb127c53b17ec165ULL,
    0xa87fea27a539e9b3ULL,0x97c560ba6b0919b5ULL,0x88b402f7fd7553abULL,
    0xf64335bcf065d3a0ULL,0xddd0467c64bce4c4ULL,0xc7caba6e7c5382edULL,
    0xb3f4e093db73a0b7ULL,0xa21727db38cb0053ULL,0x91ff83775423cc29ULL,
    0x8380dea93da4bc82ULL,0xece53cec4a314f00ULL,0xd5605fcdcf32e217ULL,
    0xc0314325637a1978ULL,0xad1c8eab5ee43ba2ULL,0x9becce62836ac5b0ULL,
    0x8c71dcd9ba0b495cULL,0xfd00b89747823938ULL,0xe3e27a444d8d991aULL
};
inline constexpr int exponents16[]{54,107,160,213,266,319,373,426,479,532,585,638,691,745,798,851,904,957,1010,1064,1117};
inline std::uint64_t multiply_lossy(std::uint64_t a,std::uint64_t b,int& exponent){
    const auto low=[](std::uint64_t value){return static_cast<std::uint32_t>(value);};
    auto value=(a>>32)*(b>>32)+(((a>>32)*low(b))>>32)+((low(a)*(b>>32))>>32);
    if(!(value&0x8000000000000000ULL)){value<<=1;--exponent;}return value;
}
inline double probe(std::u16string_view text){
    std::array<char,32> digits{};std::size_t count=0,position=0;
    const bool negative=!text.empty() && text.front()==u'-';if(negative)++position;
    bool fractional=false;int point=0,decimal_exponent=0;
    for(;position<text.size() && text[position]!=u'E' && text[position]!=u'e';++position){
        const auto character=text[position];
        if(character==u'.'){fractional=true;continue;}
        if(character<u'0' || character>u'9' || count==digits.size())return 0;
        digits[count++]=static_cast<char>(character);if(!fractional)++point;
    }
    if(position<text.size()){
        ++position;bool minus=false;
        if(position<text.size() && (text[position]==u'-' || text[position]==u'+'))minus=text[position++]==u'-';
        for(;position<text.size();++position){
            if(text[position]<u'0' || text[position]>u'9' || decimal_exponent>1000)return 0;
            decimal_exponent=decimal_exponent*10+text[position]-u'0';
        }
        if(minus)decimal_exponent=-decimal_exponent;
    }
    std::size_t start=0;while(start<count && digits[start]=='0')++start;
    point-=static_cast<int>(start);
    const auto sign=negative ? 0x8000000000000000ULL : 0ULL;
    if(start==count)return std::bit_cast<double>(sign);
    const auto consumed=(count-start)>18 ? std::size_t{18} : count-start;
    std::uint64_t value=0;for(std::size_t i=0;i<consumed;++i)value=value*10+digits[start+i]-'0';
    const int scale=point+decimal_exponent-static_cast<int>(consumed),absolute=scale<0 ? -scale : scale;
    if(absolute>=352)return std::bit_cast<double>((scale>0 ? 0x7ff0000000000000ULL : 0ULL)|sign);
    const auto shift=std::countl_zero(value);value<<=shift;int exponent=64-shift;
    if(const int index=absolute&15){
        exponent+=scale<0 ? 1-exponents[index-1] : exponents[index-1];
        value=multiply_lossy(value,powers[index+(scale<0 ? 15 : 0)-1],exponent);
    }
    if(const int index=absolute>>4){
        exponent+=scale<0 ? 1-exponents16[index-1] : exponents16[index-1];
        value=multiply_lossy(value,powers16[index+(scale<0 ? 21 : 0)-1],exponent);
    }
    if(value&1024){
        auto rounded=value+1023+((value>>11)&1);
        if(rounded<value){rounded=(rounded>>1)|0x8000000000000000ULL;++exponent;}value=rounded;
    }
    exponent+=0x3fe;
    if(exponent<=0){
        if(exponent==-52 && value>=0x8000000000000058ULL)value=1;
        else if(exponent<= -52)value=0;
        else value>>= -exponent+12;
    }else if(exponent>=0x7ff)value=0x7ff0000000000000ULL;
    else value=(static_cast<std::uint64_t>(exponent)<<52)+((value>>11)&0x000fffffffffffffULL);
    return std::bit_cast<double>(value|sign);
}
}
