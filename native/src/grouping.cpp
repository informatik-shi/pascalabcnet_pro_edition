#include "grouping.hpp"
#include "runtime_values.hpp"
#include "interfaces.hpp"
#include "sequence_guard.hpp"
#include "sequence_scope.hpp"
#include "enumerator.hpp"
#include "equality.hpp"
#include "value_hash.hpp"
#include <array>
#include <limits>
namespace abc {
namespace {
bool valid(const Program& p,Type t){return compound(t) && static_cast<unsigned>(t)-64U<p.types.size();}
Type find(const Program& p,CompoundKind kind,Type element){for(std::size_t n=0;n<p.types.size();++n)if(p.types[n].kind==kind && p.types[n].element==element && p.types[n].rank==1)return static_cast<Type>(64+n);return Type::invalid;}
void charge(Values& values,std::size_t count){if(count>values.remaining)throw runtime_error(RuntimeError::allocation_limit,values.location);values.remaining-=count;}
}
bool grouped_values_signature(const Program& p,Type output,Type input,Type owner){
    if(!valid(p,output) || !valid(p,input) || type_info(p,output).kind!=CompoundKind::sequence || type_info(p,input).kind!=CompoundKind::array || type_info(p,input).rank!=1 || type_info(p,input).element!=type_info(p,output).element)return false;
    if(owner==Type::invalid)return true;if(!valid(p,owner))return false;const auto& shape=type_info(p,owner);
    return shape.kind==CompoundKind::object_class && shape.name==grouping_class_name && shape.fields.size()==2 && shape.fields[1].type==input;
}
std::optional<GroupingMetadata> grouping_metadata(const Program& p,const ReflectedType& type){
    if(!valid(p,type.target))return {};const auto& target=type_info(p,type.target);
    const auto owner=[&](Type value)->std::optional<GroupingMetadata>{
        if(!valid(p,value))return {};const auto& shape=type_info(p,value);
        if(shape.kind!=CompoundKind::object_class || shape.name!=grouping_class_name || shape.fields.size()!=2 || !valid_value_type(p,shape.fields[0].type) || !valid(p,shape.fields[1].type))return {};
        const auto& items=type_info(p,shape.fields[1].type);if(items.kind!=CompoundKind::array || items.rank!=1 || !valid_value_type(p,items.element))return {};
        return GroupingMetadata{GroupingMetadataKind::group,shape.fields[0].type,items.element};
    };
    if(!type.implementation)return type.source==Type::invalid ? owner(type.target) : std::nullopt;
    if(type.implementation<32)return {};const auto provider=static_cast<SequenceProvider>((type.implementation-32)/16);
    const auto variant=(type.implementation-32)%16;
    if(provider==SequenceProvider::grouping && variant==0 && target.kind==CompoundKind::sequence && valid(p,target.element)){
        const auto& contract=type_info(p,target.element);auto result=owner(type.source);
        if(result && grouping_interface_type(contract) && grouping_key_type(contract)==result->key && grouping_element_type(p.types,contract)==result->element && interface_compatible(p.types,type.source,target.element)){result->kind=GroupingMetadataKind::query;return result;}
    }
    if(provider==SequenceProvider::grouped_values && target.kind==CompoundKind::enumerator){
        if(variant==1){auto result=owner(type.source);if(result && result->element==target.element){result->kind=GroupingMetadataKind::inner_cursor;return result;}}
        if(variant==0 && valid(p,type.source) && valid(p,target.element)){
            const auto& array=type_info(p,type.source);const auto& contract=type_info(p,target.element);
            if(array.kind==CompoundKind::array && array.rank==1 && array.element==target.element && grouping_interface_type(contract)){const auto key=grouping_key_type(contract),element=grouping_element_type(p.types,contract);if(valid_value_type(p,key) && valid_value_type(p,element))return GroupingMetadata{GroupingMetadataKind::outer_cursor,key,element};}
        }
    }
    return {};
}
bool grouping_signature(const Program& p,Type output,std::size_t operand){
    if((operand>>16U)>65535U)return false;
    const auto owner=static_cast<Type>(operand&65535U),callback=grouping_callback(operand);
    if(!valid(p,output) || !valid(p,owner) || !valid(p,callback))return false;
    const auto& result=type_info(p,output);const auto& group=type_info(p,owner);const auto& function=type_info(p,callback);
    if(result.kind!=CompoundKind::sequence || !valid(p,result.element) || group.kind!=CompoundKind::object_class || group.name!=grouping_class_name || group.fields.size()!=2)return false;
    const auto& contract=type_info(p,result.element);if(!grouping_interface_type(contract))return false;
    const auto key=grouping_key_type(contract),element=grouping_element_type(p.types,contract);
    if((operand&grouping_comparer_flag) && equality_contract(p.types,key)==Type::invalid)return false;
    if(group.fields[0].type!=key || !valid(p,group.fields[1].type) || !grouped_values_signature(p,find(p,CompoundKind::sequence,element),group.fields[1].type) || !interface_compatible(p.types,owner,result.element))return false;
    return function.kind==CompoundKind::callable && function.element==key && function.parameters.size()==1 && function.parameters[0].type==element && !function.parameters[0].by_reference && !function.parameters[0].variadic && find(p,CompoundKind::enumerator,element)!=Type::invalid && find(p,CompoundKind::array,result.element)!=Type::invalid;
}
std::shared_ptr<Aggregate> grouping_sequence(Values& values,Type output,Type owner,const std::shared_ptr<Aggregate>& input,const std::shared_ptr<Aggregate>& selector,const std::shared_ptr<Aggregate>& comparer,const ExecutionOptions& options){
    if(!input || input->nil)throw Error("E_ARGUMENT",values.location,"GroupBy source cannot be nil","Источник GroupBy не может быть nil");
    if(!selector || selector->nil)throw Error("E_ARGUMENT",values.location,"GroupBy selector cannot be nil","Селектор GroupBy не может быть nil");
    auto result=sequence_composed(values,output,input,SequenceProvider::grouping,options);result->sequence->callable=selector;result->sequence->second_source=comparer;result->sequence->callback=static_cast<std::size_t>(owner);return result;
}
std::shared_ptr<Aggregate> grouping_begin(Values& values,const std::shared_ptr<Aggregate>& sequence,const ExecutionOptions& options){
    SequenceDepthGuard depth(values,options);const auto& state=*sequence->sequence;
    const auto owner=static_cast<Type>(state.callback);const auto& shape=type_info(values.program,owner);const auto key_type=shape.fields[0].type,array_type=shape.fields[1].type,element=type_info(values.program,array_type).element;
    const auto group_type=type_info(values.program,sequence->type).element;auto groups=values.array(find(values.program,CompoundKind::array,group_type),0);
    struct Entry{std::int32_t hash,next;std::shared_ptr<Aggregate> group;};std::vector<Entry> entries;
    charge(values,7);std::vector<std::int32_t> buckets(7,-1);ValueHashWork work{values,options};
    const auto protocol=find(values.program,CompoundKind::enumerator,element);
    auto iterator=enumerator_invoke(values,state.source->type,protocol,EnumeratorMethod::get,state.source,options);
    enumerator_finally(values,protocol,iterator,options,[&]{
        while(std::get<bool>(enumerator_invoke(values,protocol,Type::invalid,EnumeratorMethod::move,iterator,options))){
            work.step();const auto item=enumerator_invoke(values,protocol,Type::invalid,EnumeratorMethod::current,iterator,options);
            const std::array<Value,1> arguments{item};const auto key=values.invoke_value(state.callable,arguments);
            const auto hash=equality_nil(key) ? 0 : equality_policy_hash(values,key_type,state.second_source,key,options)&0x7fffffff;
            auto bucket=static_cast<std::size_t>(hash)%buckets.size();std::shared_ptr<Aggregate> group;
            for(auto n=buckets[bucket];n>=0;n=entries[static_cast<std::size_t>(n)].next){work.step();const auto& entry=entries[static_cast<std::size_t>(n)];if(entry.hash==hash && equality_policy_value(values,key_type,state.second_source,entry.group->items[0]->value,key,options)){group=entry.group;break;}}
            if(!group){
                if(entries.size()==buckets.size()){
                    if(entries.size()>(static_cast<std::size_t>(INT32_MAX)-1)/2)throw runtime_error(RuntimeError::integer_overflow,values.location);
                    const auto size=entries.size()*2+1;charge(values,size);std::vector<std::int32_t> next(size,-1);
                    for(std::size_t n=0;n<entries.size();++n){work.step();auto& entry=entries[n];const auto b=static_cast<std::size_t>(entry.hash)%size;entry.next=next[b];next[b]=static_cast<std::int32_t>(n);}buckets=std::move(next);bucket=static_cast<std::size_t>(hash)%size;
                }
                charge(values,1);group=std::get<std::shared_ptr<Aggregate>>(values.zero(owner,true));group->items[0]->value=values.copy(key);group->items[1]->value=values.array(array_type,0);
                entries.push_back({hash,buckets[bucket],group});buckets[bucket]=static_cast<std::int32_t>(entries.size()-1);groups->items.push_back(values.cell(group_type,group));
            }
            auto& items=std::get<std::shared_ptr<Aggregate>>(group->items[1]->value)->items;items.push_back(values.cell(element,values.copy(item)));
        }
        return true;
    });
    return sequence_create(values,sequence->type,groups,SequenceProvider::grouped_values);
}
}
