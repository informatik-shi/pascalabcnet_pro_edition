#include "callable_identity.hpp"
#include "runtime_values.hpp"
#include "formatting.hpp"
#include "interfaces.hpp"
#include "reflection.hpp"
#include "type_names.hpp"
namespace abc {
namespace {
using BoundTarget=std::variant<const Aggregate*,ReflectedType>;
enum class BoundMethodKind { user, object_text, object_equals, object_hash, runtime_type, runtime_type_descriptor, native_collection };
struct BoundMethodIdentity {
 BoundTarget target;
 std::size_t method;
 BoundMethodKind kind=BoundMethodKind::user;
 Op operation=Op::halt;
 bool operator==(const BoundMethodIdentity&)const=default;
};
std::optional<BoundTarget> intrinsic_target(const Program& program,const Value& value){
 if(const auto* descriptor=std::get_if<ReflectedType>(&value)){
  if(descriptor->target!=Type::invalid)return *descriptor;
  return {};
 }
 const auto* reference=std::get_if<std::shared_ptr<Aggregate>>(&value);
 if(!reference || !*reference || (*reference)->nil)return {};
 const auto* object=reference->get();
 for(std::size_t depth=0;depth<256;++depth){
  object=record_box_identity(object);
  const auto& shape=type_info(program,object->type);
  if(shape.kind==CompoundKind::boxed_object && object->items.size()==1){
   const auto& payload=object->items[0]->value;
   if(const auto* descriptor=std::get_if<ReflectedType>(&payload)){
    if(descriptor->target!=Type::invalid)return *descriptor;
    return {};
   }
   if(const auto* nested=std::get_if<std::shared_ptr<Aggregate>>(&payload);nested && *nested && !(*nested)->nil){object=nested->get();continue;}
  }
  if(shape.kind==CompoundKind::sequence && object->sequence && object->sequence->source){
   const auto provider=object->sequence->provider;
   if(provider==SequenceProvider::user_source || provider==SequenceProvider::ordinal_range
      || collection_sequence(provider) || provider==SequenceProvider::hash_set || dictionary_provider(provider)){
    object=object->sequence->source.get();continue;
   }
  }
  return object;
 }
 return {};
}
std::optional<BoundMethodIdentity> intrinsic_method_identity(const Program& program,const Aggregate& value){
 if(!value.routine || *value.routine>=program.routines.size() || value.captures.size()!=1 || !value.captures[0])return {};
 const auto& thunk=program.routines[*value.routine];
 if(thunk.captures.size()!=1 || thunk.code.size()!=thunk.parameters.size()+5)return {};
 const auto callIndex=thunk.parameters.size()+1;
 const auto& load=thunk.code[0];const auto& call=thunk.code[callIndex];
 if(load.op!=Op::load || load.operand!=thunk.captures[0] || load.type!=value.captures[0]->type || call.type!=load.type)return {};
 BoundMethodKind kind;
 if(thunk.name.starts_with("$stdlib.bound_object_text_") && thunk.parameters.empty() && thunk.result==Type::string
    && call.op==Op::object_text && call.operand==static_cast<std::size_t>(ObjectTextMode::virtual_to_string))kind=BoundMethodKind::object_text;
 else if(thunk.name.starts_with("$stdlib.bound_runtime_type_") && thunk.parameters.empty() && thunk.result==Type::type_descriptor
    && call.op==Op::type_operation && call.operand==static_cast<std::size_t>(TypeOperation::runtime_type))
  kind=load.type==Type::type_descriptor ? BoundMethodKind::runtime_type_descriptor : BoundMethodKind::runtime_type;
 else if(thunk.name.starts_with("$stdlib.bound_member_metadata_") && call.op==Op::reflection_call
    && compound(call.type) && type_info(program,call.type).kind==CompoundKind::boxed_object){
  if(call.operand==static_cast<std::size_t>(ReflectionMethod::object_equals) && thunk.result==Type::boolean
     && thunk.parameters.size()==1 && thunk.parameters[0].type==call.type)kind=BoundMethodKind::object_equals;
  else if(call.operand==static_cast<std::size_t>(ReflectionMethod::object_hash) && thunk.result==Type::integer
     && thunk.parameters.empty())kind=BoundMethodKind::object_hash;
  else return {};
 }else return {};
 for(std::size_t n=0;n<thunk.parameters.size();++n){
  const auto& argument=thunk.code[n+1];const auto& parameter=thunk.parameters[n];
  if(parameter.by_reference || parameter.variadic || argument.op!=Op::load
     || argument.type!=parameter.type || argument.operand!=parameter.local)return {};
 }
 const auto& store=thunk.code[callIndex+1];const auto& result=thunk.code[callIndex+2];const auto& end=thunk.code[callIndex+3];
 if(store.op!=Op::store || store.type!=thunk.result || store.operand!=thunk.result_local
    || result.op!=Op::return_user || result.type!=thunk.result || end.op!=Op::return_user || end.type!=thunk.result)return {};
 if(auto target=intrinsic_target(program,value.captures[0]->value))return BoundMethodIdentity{*target,0,kind};
 return {};
}
std::optional<BoundMethodIdentity> collection_method_identity(const Program& program,const Aggregate& value){
 if(!value.routine || *value.routine>=program.routines.size() || value.captures.size()!=1 || !value.captures[0])return {};
 const auto& thunk=program.routines[*value.routine];
 const auto tail=thunk.result==Type::unit ? 1U : 3U;
 if(!thunk.name.starts_with("$native_bound_method_") || thunk.captures.size()!=1
    || thunk.code.size()!=thunk.parameters.size()+tail+2)return {};
 const auto callIndex=thunk.parameters.size()+1;
 const auto& load=thunk.code[0];const auto& call=thunk.code[callIndex];
 if(load.op!=Op::load || load.operand!=thunk.captures[0] || load.type!=value.captures[0]->type
    || call.type!=load.type || !compound(call.type))return {};
 const auto& shape=type_info(program,call.type);
 std::vector<Type> parameters;Type result=Type::invalid;bool text=false;
 if(call.op==Op::endpoint_call && endpoint_collection(shape.kind) && call.operand<=static_cast<std::size_t>(EndpointMethod::println)){
  const auto method=static_cast<EndpointMethod>(call.operand);
  if(method==EndpointMethod::add)parameters.push_back(shape.element);
  result=endpoint_result(shape.element,method);text=method==EndpointMethod::to_string;
 }else if(call.op==Op::buffer_call && call.operand<=static_cast<std::size_t>(BufferMethod::println)){
  const auto method=static_cast<BufferMethod>(call.operand);
  if(method==BufferMethod::construct || !buffer_method_allowed(shape.kind,method))return {};
  parameters=buffer_parameters(shape.kind,shape.element,method);
  result=buffer_result(call.type,shape.element,method);text=method==BufferMethod::to_string;
 }else if(call.op==Op::association_call && shape.kind==CompoundKind::association
    && call.operand<=static_cast<std::size_t>(AssociationMethod::println)){
  const auto method=static_cast<AssociationMethod>(call.operand);
  parameters=association_parameters(shape,method);result=association_result(shape,method);text=method==AssociationMethod::to_string;
 }else if(call.op==Op::linked_call && (shape.kind==CompoundKind::linked_list || node_kind(shape.kind))
    && call.operand<=static_cast<std::size_t>(LinkedMethod::println)){
  const auto method=static_cast<LinkedMethod>(call.operand);
  if(method==LinkedMethod::construct || !linked_method_allowed(shape.kind,method))return {};
  parameters=linked_parameters(call.type,shape,method);result=linked_result(call.type,shape,method);text=method==LinkedMethod::to_string;
 }else return {};
 if(result!=thunk.result || parameters.size()!=thunk.parameters.size())return {};
 for(std::size_t n=0;n<parameters.size();++n){
  const auto& parameter=thunk.parameters[n];const auto& argument=thunk.code[n+1];
  if(parameter.type!=parameters[n] || parameter.by_reference || parameter.variadic
     || argument.op!=Op::load || argument.type!=parameter.type || argument.operand!=parameter.local)return {};
 }
 const auto& end=thunk.code.back();if(end.op!=Op::return_user || end.type!=result)return {};
 if(result!=Type::unit){
  const auto& store=thunk.code[callIndex+1];const auto& returned=thunk.code[callIndex+2];
  if(store.op!=Op::store || store.type!=result || store.operand!=thunk.result_local
     || returned.op!=Op::return_user || returned.type!=result)return {};
 }
 const auto* target=std::get_if<std::shared_ptr<Aggregate>>(&value.captures[0]->value);
 if(!target || !*target || (*target)->nil || (*target)->type!=call.type)return {};
 if(text)return BoundMethodIdentity{target->get(),0,BoundMethodKind::object_text};
 return BoundMethodIdentity{target->get(),call.operand,BoundMethodKind::native_collection,call.op};
}
std::optional<BoundMethodIdentity> bound_method_identity(const Program& program,const Aggregate& value){
 if(const auto intrinsic=intrinsic_method_identity(program,value))return intrinsic;
 if(const auto collection=collection_method_identity(program,value))return collection;
 if(!value.routine || *value.routine>=program.routines.size() || value.captures.size()!=1 || !value.captures[0])return {};
 const auto& thunk=program.routines[*value.routine];
 const bool interface=thunk.name.starts_with("$stdlib.bound_interface_");
 if((!interface && !thunk.name.starts_with("$bound_method_")) || thunk.captures.size()!=1)return {};
 const auto tail=thunk.result==Type::unit ? 1U : 3U;
 if(thunk.code.size()<thunk.parameters.size()+tail+2)return {};
 const auto callIndex=thunk.code.size()-tail-1;
 const auto& call=thunk.code[callIndex];
 if(interface ? call.op!=Op::interface_call : (call.op!=Op::call_user && call.op!=Op::call_virtual))return {};
 const auto& end=thunk.code.back();
 if(end.op!=Op::return_user || end.type!=thunk.result)return {};
 if(thunk.result!=Type::unit){
  const auto& store=thunk.code[callIndex+1];const auto& result=thunk.code[callIndex+2];
  if(store.op!=Op::store || store.type!=thunk.result || store.operand!=thunk.result_local
     || result.op!=Op::return_user || result.type!=thunk.result)return {};
 }
 const auto& self=thunk.code[0];
 if(self.operand!=thunk.captures[0] || self.type!=value.captures[0]->type)return {};
 const auto* captured=std::get_if<std::shared_ptr<Aggregate>>(&value.captures[0]->value);
 if(!captured || !*captured || (*captured)->nil)return {};
 const auto* target=record_box_identity(captured->get());
 const auto& shape=type_info(program,target->type);
 if(shape.kind!=CompoundKind::object_class && !(shape.kind==CompoundKind::record && shape.native_record==NativeRecord::none))return {};
 const bool reference=!interface && shape.kind==CompoundKind::record;
 if(reference ? self.op!=Op::ref_local : self.op!=Op::load)return {};
 std::size_t next=1;
 Type receiver=self.type;
 if(next<callIndex && thunk.code[next].op==Op::interface_cast){
  const auto& cast=thunk.code[next++];
  if(interface || reference || cast.type!=receiver || (cast.operand&1U))return {};
  receiver=static_cast<Type>(cast.operand>>1U);
 }
 if(next+thunk.parameters.size()!=callIndex)return {};
 for(const auto& parameter:thunk.parameters){
  const auto& argument=thunk.code[next++];
  if(argument.op!=(parameter.by_reference ? Op::ref_local : Op::load)
     || argument.type!=parameter.type || argument.operand!=parameter.local)return {};
 }
 std::optional<std::size_t> method;
 if(interface){
  if(call.type!=receiver)return {};
  method=user_interface_method_target(program,call.type,call.operand,target->type,call.location);
 }else{
  if(call.type!=thunk.result || call.operand>=program.routines.size())return {};
  method=call.op==Op::call_virtual ? virtual_method_target(program,call.operand,target->type,call.location) : call.operand;
 }
 if(!method)return {};
 const auto& signature=program.routines[*method];
 if(signature.result!=thunk.result || signature.parameters.size()!=thunk.parameters.size()+1
    || signature.constructor || signature.abstract_method)return {};
 for(std::size_t n=0;n<thunk.parameters.size();++n){
  const auto& a=thunk.parameters[n];const auto& b=signature.parameters[n+1];
  if(a.type!=b.type || a.by_reference!=b.by_reference || a.variadic!=b.variadic)return {};
 }
 // Intrinsic wrappers and interface dispatch to the same Object override
 // share its method identity. Other user methods retain their routine slot.
 if(signature.object_to_string_override)return BoundMethodIdentity{target,0,BoundMethodKind::object_text};
 if(signature.object_equals_override)return BoundMethodIdentity{target,0,BoundMethodKind::object_equals};
 if(signature.object_hash_override)return BoundMethodIdentity{target,0,BoundMethodKind::object_hash};
 return BoundMethodIdentity{target,*method};
}
}
bool callable_compatible(const std::vector<TypeInfo>& types,Type from,Type to){
 if(!compound(from)||!compound(to)||static_cast<unsigned>(from)-64U>=types.size()||static_cast<unsigned>(to)-64U>=types.size())return false;
 const auto& a=types[static_cast<unsigned>(from)-64U];const auto& b=types[static_cast<unsigned>(to)-64U];
 if(a.kind!=CompoundKind::callable||b.kind!=CompoundKind::callable||a.element!=b.element||a.parameters.size()!=b.parameters.size())return false;
 for(std::size_t n=0;n<a.parameters.size();++n)if(a.parameters[n].type!=b.parameters[n].type||a.parameters[n].by_reference!=b.parameters[n].by_reference)return false;
 return true;
}
bool callable_equal(const Program& program,const Aggregate& a,const Aggregate& b){
 if(a.nil||b.nil)return a.nil==b.nil;
 if(a.type!=b.type)return false;
 if(a.delegate_source||b.delegate_source)return a.delegate_source&&a.delegate_source==b.delegate_source;
 const auto first=bound_method_identity(program,a);const auto second=bound_method_identity(program,b);
 if(first || second)return first && second && *first==*second;
 return a.routine==b.routine&&a.captures==b.captures;
}
std::size_t callable_hash(const Program& program,const Aggregate& value){
 if(value.nil)return 0;
 std::size_t result=static_cast<unsigned>(value.type);
 const auto mix=[&](std::size_t n){result^=n+static_cast<std::size_t>(0x9e3779b9U)+(result<<6U)+(result>>2U);};
 if(value.delegate_source)mix(std::hash<const void*>{}(value.delegate_source.get()));
 else if(const auto method=bound_method_identity(program,value)){
  mix(static_cast<std::size_t>(method->kind));mix(method->method);mix(static_cast<std::size_t>(method->operation));
  if(const auto* target=std::get_if<const Aggregate*>(&method->target))mix(std::hash<const void*>{}(*target));
  else{const auto& type=std::get<ReflectedType>(method->target);mix(static_cast<unsigned>(type.target));mix(type.implementation);mix(static_cast<unsigned>(type.source));}
 }
 else {mix(value.routine.value_or(0));for(const auto& cell:value.captures)mix(std::hash<const void*>{}(cell.get()));}
 return result;
}
Value callable_conversion(Values& values,Type to,const Value& value,bool require_non_nil){
 const auto source=std::get<std::shared_ptr<Aggregate>>(value);
 if(!source||source->nil){if(require_non_nil)throw Error("E_ARGUMENT",values.location,"Delegate target cannot be nil","Цель делегата не может быть nil");return values.zero(to);}
 if(!callable_compatible(values.program.types,source->type,to)||!source->routine)throw runtime_error(RuntimeError::invalid_bytecode,values.location);
 if(source->type==to)return source;
 if(!values.remaining)throw runtime_error(RuntimeError::allocation_limit,values.location);--values.remaining;
 auto result=std::get<std::shared_ptr<Aggregate>>(values.zero(to,true));result->routine=source->routine;result->captures=source->captures;result->delegate_source=source;
 if(values.observe_object)values.observe_object(result);return result;
}
}
