#include "comparison.hpp"
#include "comparable.hpp"
#include "interfaces.hpp"
#include "runtime_values.hpp"
#include "enumeration.hpp"
#include "big_integer_runtime.hpp"
#include "calendar.hpp"
#include "guid.hpp"
#include "sql_guid.hpp"
#include "sql_binary.hpp"
#include "decimal.hpp"
#include "nongeneric_comparable.hpp"
#include <array>
#include <bit>
#include <cmath>
#include <type_traits>
namespace abc {
namespace {
using Object=std::shared_ptr<Aggregate>;
bool nil(const Value& value){if(std::holds_alternative<NilString>(value))return true;if(const auto* p=std::get_if<Object>(&value))return !*p || (*p)->nil;if(const auto* p=std::get_if<std::shared_ptr<TextFile>>(&value))return !*p;if(const auto* p=std::get_if<ReflectedType>(&value))return p->target==Type::invalid;return false;}
[[noreturn]] void unsupported(SourceLocation location){throw Error("E_COMPARE",location,"Values do not support comparison","Значения не поддерживают сравнение");}
}
Type comparable_contract(const std::vector<TypeInfo>& types,Type element){for(std::size_t i=0;i<types.size();++i)if(types[i].kind==CompoundKind::comparable_interface && types[i].element==element)return static_cast<Type>(64+i);return Type::invalid;}
bool default_comparable(const std::vector<TypeInfo>& types,Type element){
 if(scalar(element) || enumeration(types,element))return true;
 if(compound(element) && static_cast<unsigned>(element)-64U<types.size()){
  const auto& shape=types[static_cast<unsigned>(element)-64U];
  if(decimal_type(shape) || calendar_record(shape) || guid_record_type(shape) || date_offset_record(shape)
      || sql_guid_record(shape) || sql_binary_record(shape))return true;
 }
 const auto target=comparable_contract(types,element);return target!=Type::invalid && interface_compatible(types,element,target);
}
bool builtin_object_comparable(const std::vector<TypeInfo>& types,Type type){
 if(scalar(type) || enumeration(types,type))return true;
 if(!compound(type) || static_cast<unsigned>(type)-64U>=types.size())return false;
 const auto& shape=types[static_cast<unsigned>(type)-64U];
 return shape.kind==CompoundKind::tuple || (shape.kind==CompoundKind::record
     && shape.native_record!=NativeRecord::none && default_comparable(types,type));
}
namespace {
struct ComparisonWork {
 Values& values;const ExecutionOptions& options;std::uint64_t done=0;Type object=Type::invalid;
 Type nongeneric=Type::invalid;bool nongeneric_scanned=false;
 void step(){if(done>=options.instruction_limit)throw runtime_error(RuntimeError::instruction_limit,values.location);++done;
  if(options.cancelled && options.cancelled())throw runtime_error(RuntimeError::cancelled,values.location);}
 Type object_type(){if(object!=Type::invalid)return object;
  for(std::size_t i=0;i<values.program.types.size();++i){step();if(values.program.types[i].kind==CompoundKind::boxed_object)return object=static_cast<Type>(64+i);}
  throw runtime_error(RuntimeError::invalid_bytecode,values.location);
 }
 Type nongeneric_type(){
  if(nongeneric_scanned)return nongeneric;nongeneric_scanned=true;
  for(std::size_t i=0;i<values.program.types.size();++i){step();
   if(nongeneric_comparable_type(values.program.types[i]))return nongeneric=static_cast<Type>(64+i);
  }return Type::invalid;
 }
 std::optional<int> nongeneric_compare(const Value& receiver,Type argument_type,const Value& argument,
     const std::shared_ptr<Cell>& boxed_receiver={}){
  const auto contract=nongeneric_type();if(contract==Type::invalid)return {};
  const auto* value=std::get_if<Object>(&receiver);if(!value || !*value || (*value)->nil)return {};
  const auto actual=(*value)->type;
  const auto& shape=type_info(values.program,actual);
  const bool native_box=shape.kind==CompoundKind::boxed_object && (*value)->items.size()==1
      && builtin_object_comparable(values.program.types,(*value)->items.front()->type);
  if(!native_box && ((shape.kind!=CompoundKind::object_class && !(shape.kind==CompoundKind::record && shape.native_record==NativeRecord::none))
     || !interface_compatible(values.program.types,actual,contract)))return {};
  step();const std::array<Value,1> arguments{as_object(argument_type,argument)};
  if(shape.kind==CompoundKind::record && boxed_receiver){
   const auto id=interface_target(values,contract,0,receiver,options);
   if(!values.invoke || boxed_receiver->type!=actual)throw runtime_error(RuntimeError::invalid_bytecode,values.location);
   const std::array<Value,2> input{boxed_receiver,arguments[0]};
   return std::get<std::int32_t>(values.invoke(id,input));
  }
  return std::get<std::int32_t>(interface_invoke(values,contract,0,receiver,arguments,options));
 }
 Value as_object(Type type,const Value& value){
  if(compound(type) && type_info(values.program,type).kind==CompoundKind::boxed_object)return value;
  if(compound(type) && interface_kind(type_info(values.program,type))){
   const auto& actual=std::get<Object>(value);if(!actual || actual->nil)return values.zero(object_type());
   type=actual->type;
   if(type_info(values.program,type).kind==CompoundKind::boxed_object)return value;
  }
  return values.box_value(object_type(),type,values.copy(value));
 }
};
int comparison_impl(Values& values,Type type,const Value& a,const Value& b,bool null_safe,bool ordinal_strings,const ExecutionOptions& options,ComparisonWork& work){
 work.step();
 const bool an=nil(a),bn=nil(b);if(null_safe && (an || bn))return an ? bn ? 0 : -1 : 1;
 if(type==Type::string){if(ordinal_strings)return compare_strings(a,b);if(an)throw runtime_error(RuntimeError::nil_reference,values.location);if(bn)return 1;return ordinal_strings ? compare_strings(a,b) : compare_culture_strings(string_text(a),string_text(b),values.location,options);}
 if(compound(type) && !enumeration(values.program,type)){
  const auto& shape=type_info(values.program,type);
  if(shape.kind==CompoundKind::new_set)unsupported(values.location);
  if(shape.kind==CompoundKind::boxed_object){
   if(an)throw runtime_error(RuntimeError::nil_reference,values.location);if(bn)return 1;
   if(values.equal(a,b))return 0;
   const auto& first=std::get<Object>(a);const auto& second=std::get<Object>(b);
   if(first->items.empty() || second->items.empty())unsupported(values.location);
   const auto& left=*first->items.front();const auto& right=*second->items.front();
   const bool primitive=scalar(left.type) || enumeration(values.program,left.type);
   const bool native_record=compound(left.type) && type_info(values.program,left.type).kind==CompoundKind::record
    && type_info(values.program,left.type).native_record!=NativeRecord::none && default_comparable(values.program.types,left.type);
   // Object's default ordering uses nongeneric IComparable. Do not treat a
   // user class's generic IComparable<T> implementation as that contract.
   const bool tuple=compound(left.type) && type_info(values.program,left.type).kind==CompoundKind::tuple;
   if(primitive || native_record || tuple){
    if(left.type!=right.type)unsupported(values.location);
    return comparison_impl(values,left.type,left.value,right.value,false,ordinal_strings,options,work);
   }
   if(const auto result=work.nongeneric_compare(left.value,type,b,first->items.front()))return *result;
   if(const auto result=work.nongeneric_compare(right.value,type,a,second->items.front()))
    return std::bit_cast<std::int32_t>(std::uint32_t{0}-static_cast<std::uint32_t>(*result));
   unsupported(values.location);
  }
  if(shape.kind==CompoundKind::tuple){
   if(an)throw runtime_error(RuntimeError::nil_reference,values.location);if(bn)return 1;
   const auto& first=std::get<Object>(a);const auto& second=std::get<Object>(b);
   if(null_safe && first==second)return 0;
   if(first->items.size()!=shape.fields.size() || second->items.size()!=shape.fields.size())throw runtime_error(RuntimeError::invalid_bytecode,values.location);
   const auto object=work.object_type();
   for(std::size_t i=0;i<shape.fields.size();++i){
    work.step();const auto field=shape.fields[i].type;
    auto left=values.box_value(object,field,values.copy(first->items[i]->value));
    auto right=values.box_value(object,field,values.copy(second->items[i]->value));
    const auto result=comparison_impl(values,object,left,right,true,ordinal_strings,options,work);if(result)return result;
   }
   return 0;
  }
  if(decimal_type(shape))return compare_decimal_values(a,b,values.location);
  if(calendar_record(shape))return compare_calendar_values(a,b);
  if(guid_record_type(shape))return compare_guid(a,b);
  if(date_offset_record(shape))return compare_date_offsets(a,b);
  if(sql_guid_record(shape))return compare_sql_guids(a,b);
  if(sql_binary_record(shape))return compare_sql_binaries(a,b);
  const auto target=comparable_contract(values.program.types,type);
  if(target!=Type::invalid && interface_compatible(values.program.types,type,target)){if(an)throw runtime_error(RuntimeError::nil_reference,values.location);const std::array<Value,1> arguments{b};return std::get<std::int32_t>(interface_invoke(values,target,0,a,arguments,options));}
  if(null_safe && shape.kind!=CompoundKind::record && std::get<Object>(a)==std::get<Object>(b))return 0;
  if(work.nongeneric_type()!=Type::invalid){
   if(const auto result=work.nongeneric_compare(a,type,b))return *result;
   if(const auto result=work.nongeneric_compare(b,type,a))
    return std::bit_cast<std::int32_t>(std::uint32_t{0}-static_cast<std::uint32_t>(*result));
  }
  unsupported(values.location);
 }
 if(!scalar(type) && !enumeration(values.program,type)){if(null_safe && values.equal(a,b))return 0;unsupported(values.location);}
 if(const auto* number=std::get_if<BigInteger>(&a))big_work((number->bits()+std::get<BigInteger>(b).bits())/28+1,values.location,options);
 return std::visit([&](const auto& x)->int {using T=std::decay_t<decltype(x)>;
  if constexpr(std::is_arithmetic_v<T> || std::is_same_v<T,BigInteger>){const auto y=std::get<T>(b);if constexpr(std::is_integral_v<T> && !std::is_same_v<T,bool> && sizeof(T)<4)return int(x)-int(y);if constexpr(std::is_floating_point_v<T>){if(std::isnan(x))return std::isnan(y) ? 0 : -1;if(std::isnan(y))return 1;}return x<y ? -1 : x>y ? 1 : 0;}
  else if constexpr(std::is_same_v<T,EnumValue>){const auto y=std::get<T>(b);return x.value<y.value ? -1 : x.value>y.value ? 1 : 0;}
  else{unsupported(values.location);}
 },a);
}
}
int comparison_value(Values& values,Type type,const Value& a,const Value& b,bool null_safe,bool ordinal_strings,const ExecutionOptions& options){
 ComparisonWork work{values,options};return comparison_impl(values,type,a,b,null_safe,ordinal_strings,options,work);
}
Value object_comparable_invoke(Values& values,const Value& receiver,const Value& argument,const ExecutionOptions& options){
 ComparisonWork work{values,options};work.step();
 const auto& first=std::get<Object>(receiver);const auto& second=std::get<Object>(argument);
 if(!first || first->nil)throw runtime_error(RuntimeError::nil_reference,values.location);
 if(first->items.size()!=1 || !builtin_object_comparable(values.program.types,first->items.front()->type))
  throw runtime_error(RuntimeError::invalid_bytecode,values.location);
 if(!second || second->nil)return std::int32_t{1};
 if(second->items.size()!=1 || first->items.front()->type!=second->items.front()->type)unsupported(values.location);
 const auto& left=*first->items.front();const auto& right=*second->items.front();work.object=first->type;
 // Direct IComparable has no ObjectComparer's reference shortcut. A tuple
 // still compares its fields when both arguments refer to the same tuple.
 return std::int32_t{comparison_impl(values,left.type,left.value,right.value,false,false,options,work)};
}
bool comparer_is_default(const Aggregate& value){return value.items.size()==1 && std::get<Object>(value.items[0]->value)->nil;}
Value comparer_create(Values& values,Type owner,const Value* callback,const ExecutionOptions& options){
 const auto& type=type_info(values.program,owner);if(type.kind!=CompoundKind::comparer)throw runtime_error(RuntimeError::invalid_bytecode,values.location);
 if(!options.instruction_limit)throw runtime_error(RuntimeError::instruction_limit,values.location);if(options.cancelled && options.cancelled())throw runtime_error(RuntimeError::cancelled,values.location);
 if(callback)(void)values.callable_target(std::get<Object>(*callback));
 else for(const auto& item:values.default_comparers)if(item.first==owner)if(auto cached=item.second.lock())return cached;
 if(!values.remaining)throw runtime_error(RuntimeError::allocation_limit,values.location);--values.remaining;
 auto result=std::get<Object>(values.zero(owner,true));result->items.push_back(values.cell(type.key,callback ? *callback : values.zero(type.key)));
 if(values.observe_object)values.observe_object(result);if(!callback)values.default_comparers.push_back({owner,result});return result;
}
Value comparer_invoke(Values& values,Type owner,const Value& receiver,std::span<const Value> arguments,const ExecutionOptions& options){
 const auto& type=type_info(values.program,owner);if(type.kind!=CompoundKind::comparer_interface || arguments.size()!=2)throw runtime_error(RuntimeError::invalid_bytecode,values.location);
 const auto object=std::get<Object>(receiver);if(!object || object->nil)throw runtime_error(RuntimeError::nil_reference,values.location);
 if(type_info(values.program,object->type).kind==CompoundKind::object_class)return interface_invoke(values,owner,0,receiver,arguments,options);
 const auto& actual=type_info(values.program,object->type);if(actual.kind!=CompoundKind::comparer || actual.element!=type.element || object->items.size()!=1)throw runtime_error(RuntimeError::invalid_bytecode,values.location);
 const auto function=std::get<Object>(object->items[0]->value);
 if(function->nil)return std::int32_t{comparison_value(values,type.element,arguments[0],arguments[1],true,false,options)};
 return values.invoke_value(function,arguments);
}
}
