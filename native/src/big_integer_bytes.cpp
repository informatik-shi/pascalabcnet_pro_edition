#include "big_integer_bytes.hpp"
#include "big_integer_runtime.hpp"
#include "composite_format.hpp"
#include "number_format.hpp"
#include "runtime_values.hpp"

namespace abc {
namespace {
Type byte_array(std::size_t operation){return static_cast<Type>(operation>>8U);}
BigIntegerBytesMethod method(std::size_t operation){return static_cast<BigIntegerBytesMethod>(operation&255U);}
}
bool big_integer_bytes_signature(const Program& program,std::size_t operation){
    const auto raw_type=operation>>8U;
    if((operation&255U)>static_cast<unsigned>(BigIntegerBytesMethod::from_bytes)
        || raw_type<64U || raw_type-64U>=program.types.size())return false;
    const auto type=byte_array(operation);
    const auto& shape=type_info(program,type);
    return shape.kind==CompoundKind::array && shape.rank==1 && shape.element==Type::byte;
}
std::vector<Type> big_integer_bytes_parameters(std::size_t operation){
    return {method(operation)==BigIntegerBytesMethod::to_bytes ? Type::big_integer : byte_array(operation)};
}
Type big_integer_bytes_result(std::size_t operation){
    return method(operation)==BigIntegerBytesMethod::to_bytes ? byte_array(operation) : Type::big_integer;
}
Value big_integer_bytes_invoke(Values& values,std::size_t operation,std::span<const Value> arguments,const ExecutionOptions& options){
    const auto location=values.location;
    if(method(operation)==BigIntegerBytesMethod::to_bytes){
        const auto& number=std::get<BigInteger>(arguments[0]);
        auto hex=format_big_number(number,u"X",{},location,options);
        if(hex.size()%2)hex.insert(hex.begin(),number.negative() ? u'F' : u'0');
        auto result=values.array(byte_array(operation),hex.size()/2);
        const auto digit=[](char16_t ch){return ch<=u'9' ? ch-u'0' : ch-u'A'+10;};
        for(std::size_t i=0;i<result->items.size();++i){
            const auto at=hex.size()-2*(i+1);
            result->items[i]->value=static_cast<std::uint8_t>((digit(hex[at])<<4)|digit(hex[at+1]));
        }
        return result;
    }
    const auto& bytes=std::get<std::shared_ptr<Aggregate>>(arguments[0]);
    if(!bytes || bytes->nil)throw Error("E_ARGUMENT",location,"BigInteger byte array cannot be nil",
        "Массив байтов BigInteger не может быть nil");
    big_work(bytes->items.size(),location,options);
    if(bytes->items.empty())return BigInteger{};
    const auto octet=[&](std::size_t index){return std::get<std::uint8_t>(bytes->items[index]->value);};
    auto size=bytes->items.size();
    const bool negative=(octet(size-1)&128U)!=0;
    const auto extension=negative ? 255U : 0U;
    // Redundant sign bytes are legal, including arrays larger than the native
    // number limit whose significant value is small.
    while(size>1 && octet(size-1)==extension && ((octet(size-2)&128U)!=0)==negative)--size;
    if(size>BigInteger::max_bits/8+1)throw runtime_error(RuntimeError::big_integer_limit,location);
    const auto limbs=(size*8+27)/28+1;
    big_work(limbs*limbs,location,options);
    return checked_big(location,[&] {
        constexpr char alphabet[]="0123456789ABCDEF";
        std::string hex;hex.reserve(size*2);
        for(auto i=size;i>0;--i){
            const auto value=static_cast<unsigned>(octet(i-1))^(negative ? 255U : 0U);
            hex.push_back(alphabet[value>>4U]);hex.push_back(alphabet[value&15U]);
        }
        auto result=BigInteger::parse(hex,16);
        if(negative)result=result.add(BigInteger::from_signed(1)).negated();
        return result;
    });
}
}
