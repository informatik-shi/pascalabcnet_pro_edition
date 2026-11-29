#include "compound.hpp"
#include "runtime_values.hpp"
#include "big_integer_runtime.hpp"
#include "list_operations.hpp"
#include "stdlib.hpp"
#include "sequences.hpp"
#include "integer_values.hpp"
#include "mixed_array_concat.hpp"
#include <array>

namespace abc {
bool compound_reference(CompoundMethod method){return method<=CompoundMethod::big_multiply;}
bool compound_signature(const Program& program,Type owner,CompoundMethod method) {
    if(is_mixed_array_concat(method))return mixed_array_concat_signature(program,owner,method);
    if(method>CompoundMethod::matrix_in)return false;
    if(method==CompoundMethod::string_in || method==CompoundMethod::string_contains)return owner==Type::string;
    if(method<=CompoundMethod::text_repeat)return string_type(owner);
    if(method<=CompoundMethod::big_multiply)return owner==Type::big_integer;
    if(!compound(owner) || static_cast<unsigned>(owner)-64U>=program.types.size())return false;
    const auto kind=type_info(program,owner).kind;
    if(method==CompoundMethod::sequence_in)return kind==CompoundKind::sequence
        || (kind==CompoundKind::array && type_info(program,owner).rank==1 && integer_type(type_info(program,owner).element));
    if(method==CompoundMethod::matrix_in)return kind==CompoundKind::array && type_info(program,owner).rank==2;
    if(method>=CompoundMethod::array_concat)return kind==CompoundKind::array && type_info(program,owner).rank==1;
    return method==CompoundMethod::endpoint_add ? endpoint_collection(kind) : kind==CompoundKind::list;
}
std::vector<Type> compound_parameters(const Program& program,Type owner,CompoundMethod method) {return compound_parameters(program.types,owner,method);}
std::vector<Type> compound_parameters(const std::vector<TypeInfo>& types,Type owner,CompoundMethod method) {
    if(is_mixed_array_concat(method))return mixed_array_concat_parameters(types,method);
    if(method==CompoundMethod::string_in || method==CompoundMethod::string_contains)return {Type::string,Type::string};
    if(method==CompoundMethod::sequence_in && types.at(static_cast<unsigned>(owner)-64U).kind==CompoundKind::array)return {Type::int64,owner};
    if(method==CompoundMethod::sequence_in || method==CompoundMethod::matrix_in)return {types.at(static_cast<unsigned>(owner)-64U).element,owner};
    if(method==CompoundMethod::text_add)return {reference_type(owner),Type::string};
    if(method==CompoundMethod::text_integer || method==CompoundMethod::text_repeat)return {reference_type(owner),Type::integer};
    if(method==CompoundMethod::text_real)return {reference_type(owner),Type::real};
    if(method<=CompoundMethod::big_multiply)return {reference_type(owner),owner};
    if(method==CompoundMethod::list_repeat || method==CompoundMethod::array_repeat)return {owner,Type::integer};
    if(method==CompoundMethod::list_repeat_reverse || method==CompoundMethod::array_repeat_reverse)return {Type::integer,owner};
    return {owner,method==CompoundMethod::list_add || method==CompoundMethod::endpoint_add ? types.at(static_cast<unsigned>(owner)-64U).element : owner};
}
Type compound_result(Type owner,CompoundMethod method) {
    if(is_mixed_array_concat(method))return owner;
    if(method>=CompoundMethod::string_in)return Type::boolean;
    return method==CompoundMethod::list_concat || method==CompoundMethod::list_repeat || method==CompoundMethod::list_repeat_reverse || method>=CompoundMethod::array_concat ? owner : Type::unit;
}
void Values::append_endpoint(const std::shared_ptr<Aggregate>& collection,const Value& item) {
    if (!collection->ends) throw runtime_error(RuntimeError::invalid_bytecode,location);
    auto value=copy(item);
    if (!remaining) throw runtime_error(RuntimeError::allocation_limit,location);
    --remaining;
    auto node=std::make_shared<EndpointNode>(std::move(value));
    auto& ends=*collection->ends;
    if (type_info(program,collection->type).kind==CompoundKind::stack) {
        node->next=std::move(ends.head);
        ends.head=std::move(node);
    } else {
        if (ends.tail) ends.tail->next=node;
        else ends.head=node;
        ends.tail=std::move(node);
    }
}
namespace {
void require(const std::shared_ptr<Aggregate>& value,SourceLocation location) {if(!value || value->nil)throw runtime_error(RuntimeError::nil_reference,location);}
std::shared_ptr<Aggregate> copy_list(Values& values,const std::shared_ptr<Aggregate>& source,const ExecutionOptions& options) {
    big_work(source->items.size(),values.location,options);
    auto result=values.array(source->type,source->items.size(),true);
    for(std::size_t i=0;i<source->items.size();++i){
        if((i&255U)==0 && options.cancelled && options.cancelled())throw runtime_error(RuntimeError::cancelled,values.location);
        values.write(result->items[i],source->items[i]->value);values.own_list_cell(result->items[i],result);
    }
    result->version=0;return result;
}
}
Value compound_invoke(Values& values,Type owner,CompoundMethod method,std::span<const Value> arguments,const ExecutionOptions& options) {
    if(!compound_signature(values.program,owner,method) || arguments.size()!=2)throw runtime_error(RuntimeError::invalid_bytecode,values.location);
    try {
        if(is_mixed_array_concat(method))return mixed_array_concat_invoke(values,owner,method,arguments,options);
        if(method==CompoundMethod::string_in || method==CompoundMethod::string_contains){
            const auto receiver=method==CompoundMethod::string_in ? 1U : 0U;
            if(std::holds_alternative<NilString>(arguments[receiver]))throw runtime_error(RuntimeError::nil_reference,values.location);
            if(std::holds_alternative<NilString>(arguments[1U-receiver]))throw runtime_error(RuntimeError::search_value_nil,values.location);
            const auto& text=string_text(arguments[receiver]);const auto& needle=string_text(arguments[1U-receiver]);
            if(needle.empty())return true;
            if(needle.size()>text.size())return false;
            std::uint64_t work=0;
            for(std::size_t i=0;i<=text.size()-needle.size();++i){
                std::size_t j=0;
                for(;j<needle.size();++j){
                    if(work>=options.instruction_limit)throw runtime_error(RuntimeError::instruction_limit,values.location);
                    if((work++&255U)==0 && options.cancelled && options.cancelled())throw runtime_error(RuntimeError::cancelled,values.location);
                    if(text[i+j]!=needle[j])break;
                }
                if(j==needle.size())return true;
            }
            return false;
        }
        if(method==CompoundMethod::sequence_in && type_info(values.program,owner).kind==CompoundKind::array){
            const auto element=type_info(values.program,owner).element;
            const auto number=std::get<std::int64_t>(arguments[0]);
            if(small_integer(element)){
                const auto [minimum,maximum]=small_integer_bounds(element);
                if(number<minimum || number>maximum)return false;
            }else if(element==Type::integer){if(number<INT32_MIN || number>INT32_MAX)return false;}
            else if(element==Type::longword){if(number<0 || static_cast<std::uint64_t>(number)>UINT32_MAX)return false;}
            else if(element==Type::uint64 && number<0)return false;
            const auto source=std::get<std::shared_ptr<Aggregate>>(arguments[1]);
            if(!source || source->nil)throw Error("E_ARGUMENT",values.location,"Source array cannot be nil","Исходный массив не может быть nil");
            std::uint64_t work=0;
            for(const auto& item:source->items){
                if(work>=options.instruction_limit)throw runtime_error(RuntimeError::instruction_limit,values.location);
                if((work++&255U)==0 && options.cancelled && options.cancelled())throw runtime_error(RuntimeError::cancelled,values.location);
                if(element==Type::uint64 ? std::get<std::uint64_t>(item->value)==static_cast<std::uint64_t>(number)
                    : integral_number(item->value,values.location)==number)return true;
            }
            return false;
        }
        if(method==CompoundMethod::sequence_in || method==CompoundMethod::matrix_in){
            const auto source=std::get<std::shared_ptr<Aggregate>>(arguments[1]);require(source,values.location);
            if(method==CompoundMethod::sequence_in)return sequence_query(values,source,SequenceQuery::contains,arguments[0],options);
            std::uint64_t work=0;
            for(const auto& item:source->items){
                if(work>=options.instruction_limit)throw runtime_error(RuntimeError::instruction_limit,values.location);
                if((work++&255U)==0 && options.cancelled && options.cancelled())throw runtime_error(RuntimeError::cancelled,values.location);
                if(values.equal(item->value,arguments[0]))return true;
            }
            return false;
        }
        if(compound_reference(method)) {
            const auto& target=std::get<std::shared_ptr<Cell>>(arguments[0]);
            if(!target || target->type!=owner)throw runtime_error(RuntimeError::invalid_bytecode,values.location);
            // A var parameter observes the current cell only after all caller arguments.
            const auto& right=arguments[1];Value result;
            if(owner==Type::big_integer){
                result=big_binary(method==CompoundMethod::big_add ? Op::add : method==CompoundMethod::big_subtract ? Op::subtract : Op::multiply,std::get<BigInteger>(target->value),std::get<BigInteger>(right),values.location,options);
                const auto& number=std::get<BigInteger>(result);if(!number.shares_storage(std::get<BigInteger>(target->value)) && !number.shares_storage(std::get<BigInteger>(right)))values.number(result);
            } else if(method==CompoundMethod::text_repeat) {
                const auto count=std::get<std::int32_t>(right);big_work(count>0 ? static_cast<std::uint32_t>(count) : 0,values.location,options);
                const std::array<Value,2> args{target->value,right};result=*stdlib::invoke_text(stdlib::Function::repeat_string,args,values.location);
            } else {
                Value suffix=right;
                if(method==CompoundMethod::text_integer || method==CompoundMethod::text_real){const std::array<Value,1> args{right};suffix=*stdlib::invoke_text(method==CompoundMethod::text_integer ? stdlib::Function::int_to_str : stdlib::Function::float_to_str,args,values.location);}
                const auto& first=string_text(target->value);const auto& last=string_text(suffix);
                if(first.size()>1'048'576 || last.size()>1'048'576-first.size())throw runtime_error(RuntimeError::string_limit,values.location);
                big_work((first.size()+last.size())/64+1,values.location,options);result=first+last;
            }
            if (short_string(owner)) {
                auto& text=std::get<std::u16string>(result);
                text.resize(std::min(text.size(),static_cast<std::size_t>(short_string_capacity(owner))));
            }
            values.write(target,result);return false;
        }
        const auto reversed=method==CompoundMethod::list_repeat_reverse || method==CompoundMethod::array_repeat_reverse;
        const auto object=std::get<std::shared_ptr<Aggregate>>(arguments[reversed ? 1 : 0]);require(object,values.location);
        const auto element=type_info(values.program,owner).element;
        if(method>=CompoundMethod::array_concat){
            // PABCSystem array operators validate references after both operands.
            const auto concat=method==CompoundMethod::array_concat;
            const auto right=concat ? std::get<std::shared_ptr<Aggregate>>(arguments[1]) : object;
            if(concat)require(right,values.location);
            const auto count=concat ? std::int32_t{1} : std::get<std::int32_t>(arguments[reversed ? 0 : 1]);
            if(count<0)throw runtime_error(RuntimeError::array_repeat_range,values.location);
            const auto first=object->items.size(),last=right->items.size();
            const auto maximum=static_cast<std::size_t>(INT32_MAX);
            if(first>maximum || last>maximum || (concat ? last>maximum-first : count!=0 && first>maximum/static_cast<std::uint32_t>(count)))
                throw runtime_error(RuntimeError::integer_overflow,values.location);
            const auto total=concat ? first+last : first*static_cast<std::uint32_t>(count);
            // Even empty repeated arrays execute the source's n CopyTo calls.
            const auto copies=concat || first==1 ? std::size_t{1} : static_cast<std::uint32_t>(count);
            big_work(total+copies,values.location,options);
            auto result=values.array(owner,total,true);
            for(std::size_t i=0;i<total;++i){
                if((i&255U)==0 && options.cancelled && options.cancelled())throw runtime_error(RuntimeError::cancelled,values.location);
                const auto& item=concat ? (i<first ? object->items[i] : right->items[i-first]) : object->items[i%first];
                values.write(result->items[i],item->value);
            }
            return result;
        }
        if(method==CompoundMethod::endpoint_add){
            values.append_endpoint(object,arguments[1]);
            return false;
        }
        if(method==CompoundMethod::list_add){
            values.grow_list(object,object->items.size()+1);auto cell=values.cell(element,values.copy(arguments[1]));values.own_list_cell(cell,object);values.list_append_cell(object,std::move(cell));++object->version;return false;
        }
        if(method==CompoundMethod::list_range || method==CompoundMethod::list_concat){
            const auto right=std::get<std::shared_ptr<Aggregate>>(arguments[1]);require(right,values.location);
            auto result=method==CompoundMethod::list_concat ? copy_list(values,object,options) : object;
            list_bulk(values,result,right,false,0,options);return method==CompoundMethod::list_concat ? Value{result} : Value{false};
        }
        const auto count=std::get<std::int32_t>(arguments[reversed ? 0 : 1]);
        if(count<0)throw runtime_error(RuntimeError::list_repeat_range,values.location);
        big_work(static_cast<std::uint32_t>(count),values.location,options);
        auto result=values.array(owner,0,true);
        for(std::int32_t i=0;i<count;++i){
            if((i&255)==0 && options.cancelled && options.cancelled())throw runtime_error(RuntimeError::cancelled,values.location);
            list_bulk(values,result,object,false,0,options);
        }
        return result;
    }catch(const std::bad_alloc&){throw runtime_error(RuntimeError::allocation_limit,values.location);}
     catch(const std::length_error&){throw runtime_error(RuntimeError::allocation_limit,values.location);}
}
}
