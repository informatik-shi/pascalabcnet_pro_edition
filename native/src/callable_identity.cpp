#include "callable_identity.hpp"
#include "runtime_values.hpp"
#include "formatting.hpp"
#include "interfaces.hpp"
namespace abc {
namespace {
const Aggregate* object_text_target(const Program& program,const Aggregate& value){
 if(!value.routine || *value.routine>=program.routines.size() || value.captures.size()!=1 || !value.captures[0])return nullptr;
 const auto& routine=program.routines[*value.routine];
 if(!routine.name.starts_with("$stdlib.bound_object_text_") || !routine.parameters.empty()
    || routine.result!=Type::string || routine.captures.size()!=1 || routine.code.size()!=5)return nullptr;
 const auto& load=routine.code[0];const auto& text=routine.code[1];const auto& store=routine.code[2];
 const auto& result=routine.code[3];const auto& end=routine.code[4];
 if((load.op!=Op::load && load.op!=Op::load_global) || load.operand!=routine.captures[0]
    || text.op!=Op::object_text || text.operand!=static_cast<std::size_t>(ObjectTextMode::virtual_to_string)
    || store.op!=Op::store || store.type!=Type::string || store.operand!=routine.result_local
    || result.op!=Op::return_user || result.type!=Type::string
    || end.op!=Op::return_user || end.type!=Type::string)return nullptr;
 const auto* target=std::get_if<std::shared_ptr<Aggregate>>(&value.captures[0]->value);
 if(!target || !*target || (*target)->nil)return nullptr;
 const auto* object=record_box_identity(target->get());
 if(type_info(program,object->type).kind==CompoundKind::boxed_object && object->items.size()==1){
  if(const auto* payload=std::get_if<std::shared_ptr<Aggregate>>(&object->items[0]->value);payload && *payload && !(*payload)->nil)
   object=record_box_identity(payload->get());
 }
 return object;
}
struct BoundMethodIdentity {
 const Aggregate* target;
 std::size_t method;
 bool object_text=false;
 bool operator==(const BoundMethodIdentity&)const=default;
};
std::optional<BoundMethodIdentity> bound_method_identity(const Program& program,const Aggregate& value){
 if(const auto* target=object_text_target(program,value))return BoundMethodIdentity{target,0,true};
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
 // Object.ToString wrappers and interface dispatch to the same override share
 // the virtual Object method identity. Other user methods retain their slot.
 if(signature.object_to_string_override)return BoundMethodIdentity{target,0,true};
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
  mix(static_cast<std::size_t>(method->object_text ? Op::object_text : Op::call_user));
  mix(method->method);mix(std::hash<const void*>{}(method->target));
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
