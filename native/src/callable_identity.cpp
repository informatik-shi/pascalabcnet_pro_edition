#include "callable_identity.hpp"
#include "runtime_values.hpp"
#include "formatting.hpp"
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
 const auto* first=object_text_target(program,a);const auto* second=object_text_target(program,b);
 if(first || second)return first && first==second;
 return a.routine==b.routine&&a.captures==b.captures;
}
std::size_t callable_hash(const Program& program,const Aggregate& value){
 if(value.nil)return 0;
 std::size_t result=static_cast<unsigned>(value.type);
 const auto mix=[&](std::size_t n){result^=n+static_cast<std::size_t>(0x9e3779b9U)+(result<<6U)+(result>>2U);};
 if(value.delegate_source)mix(std::hash<const void*>{}(value.delegate_source.get()));
 else if(const auto* target=object_text_target(program,value)){
  mix(static_cast<std::size_t>(Op::object_text));mix(std::hash<const void*>{}(target));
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
