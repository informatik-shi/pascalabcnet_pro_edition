#include "mixed_array_concat.hpp"
#include "runtime_values.hpp"
#include "integer_values.hpp"
#include <array>

namespace abc {
namespace {
constexpr std::array elements{Type::byte,Type::shortint,Type::smallint,Type::word,
    Type::longword,Type::int64,Type::uint64};
static_assert(static_cast<unsigned>(CompoundMethod::array_concat_integer_uint64)
    -static_cast<unsigned>(CompoundMethod::array_concat_byte_integer)==13);
std::size_t position(CompoundMethod method) {
    return static_cast<unsigned>(method)-static_cast<unsigned>(CompoundMethod::array_concat_byte_integer);
}
Type array_type(const std::vector<TypeInfo>& types,Type element) {
    for(std::size_t i=0;i<types.size();++i)
        if(types[i].kind==CompoundKind::array && types[i].rank==1 && types[i].element==element)
            return static_cast<Type>(64+i);
    return Type::invalid;
}
}
std::optional<CompoundMethod> mixed_array_concat_method(Type left,Type right) {
    if((left==Type::integer)==(right==Type::integer))return std::nullopt;
    const auto other=left==Type::integer ? right : left;
    for(std::size_t i=0;i<elements.size();++i)if(elements[i]==other)
        return static_cast<CompoundMethod>(static_cast<unsigned>(CompoundMethod::array_concat_byte_integer)
            +2*i+(left==Type::integer ? 1 : 0));
    return std::nullopt;
}
Type mixed_array_concat_element(CompoundMethod method) {
    if(!is_mixed_array_concat(method))return Type::invalid;
    const auto other=elements[position(method)/2];
    return other==Type::uint64 ? Type::uint64
        : other==Type::int64 || other==Type::longword ? Type::int64 : Type::integer;
}
std::vector<Type> mixed_array_concat_parameters(const std::vector<TypeInfo>& types,CompoundMethod method) {
    if(!is_mixed_array_concat(method))return {};
    const auto other=array_type(types,elements[position(method)/2]),integer=array_type(types,Type::integer);
    return position(method)%2 ? std::vector<Type>{integer,other} : std::vector<Type>{other,integer};
}
bool mixed_array_concat_signature(const Program& program,Type owner,CompoundMethod method) {
    if(!is_mixed_array_concat(method) || !compound(owner)
        || static_cast<unsigned>(owner)-64U>=program.types.size())return false;
    const auto& type=type_info(program,owner);
    if(type.kind!=CompoundKind::array || type.rank!=1 || type.element!=mixed_array_concat_element(method))return false;
    const auto parameters=mixed_array_concat_parameters(program.types,method);
    return parameters.size()==2 && parameters[0]!=Type::invalid && parameters[1]!=Type::invalid;
}
Value mixed_array_concat_invoke(Values& values,Type owner,CompoundMethod method,
    std::span<const Value> arguments,const ExecutionOptions& options) {
    if(!mixed_array_concat_signature(values.program,owner,method) || arguments.size()!=2)
        throw runtime_error(RuntimeError::invalid_bytecode,values.location);
    const auto other_index=position(method)%2 ? 1U : 0U;
    const auto other=std::get<std::shared_ptr<Aggregate>>(arguments[other_index]);
    const auto integer=std::get<std::shared_ptr<Aggregate>>(arguments[1U-other_index]);
    const auto output=mixed_array_concat_element(method);
    const auto require=[&](const auto& array){if(!array || array->nil)
        throw Error("E_ARGUMENT",values.location,"Source array cannot be nil","Исходный массив не может быть nil");};
    std::uint64_t work=0;
    const auto tick=[&]{
        if(work>=options.instruction_limit)throw runtime_error(RuntimeError::instruction_limit,values.location);
        if((work++&255U)==0 && options.cancelled && options.cancelled())
            throw runtime_error(RuntimeError::cancelled,values.location);
    };
    if(output==Type::uint64){
        // The source validates the Integer operand before converting either array.
        require(integer);
        for(const auto& item:integer->items){tick();if(std::get<std::int32_t>(item->value)<0)
            throw Error("E_ARGUMENT",values.location,"Out of type range in array operation","Выход за границы типа массива");}
    }
    require(other);require(integer);
    const auto first=other->items.size(),last=integer->items.size();
    if(first>INT32_MAX || last>static_cast<std::size_t>(INT32_MAX)-first)
        throw runtime_error(RuntimeError::integer_overflow,values.location);
    const auto total=first+last;
    if(total>options.instruction_limit-work)throw runtime_error(RuntimeError::instruction_limit,values.location);
    auto result=values.array(owner,total,true);
    // All fourteen source overloads place the non-Integer operand first.
    for(std::size_t i=0;i<total;++i){
        tick();const auto& item=(i<first ? other->items[i] : integer->items[i-first])->value;
        Value converted;
        if(output==Type::uint64)converted=i<first ? item : Value{static_cast<std::uint64_t>(std::get<std::int32_t>(item))};
        else if(output==Type::int64)converted=integral_number(item,values.location);
        else converted=static_cast<std::int32_t>(integral_number(item,values.location));
        values.write(result->items[i],converted);
    }
    return result;
}
}
