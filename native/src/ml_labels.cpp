#include "ml_labels.hpp"
#include "runtime_values.hpp"
#include <unordered_map>
#include <unordered_set>
#include <type_traits>

namespace abc {
namespace {
using Object=std::shared_ptr<Aggregate>;
Type array_type(const Program& p,Type element){for(std::size_t n=0;n<p.types.size();++n){const auto& t=p.types[n];if(t.kind==CompoundKind::array && t.rank==1 && t.element==element)return static_cast<Type>(64+n);}return Type::invalid;}
bool array_of(const Program& p,Type type,Type element){return compound(type) && static_cast<unsigned>(type)-64U<p.types.size() && type_info(p,type).kind==CompoundKind::array && type_info(p,type).rank==1 && type_info(p,type).element==element;}
struct Work {
    Values& values;const ExecutionOptions& options;std::uint64_t used=0;
    void step(std::size_t count=1){if(count>options.instruction_limit-used)throw runtime_error(RuntimeError::instruction_limit,values.location);used+=count;if(options.cancelled && options.cancelled())throw runtime_error(RuntimeError::cancelled,values.location);}
    void allocate(std::size_t count){if(count>values.remaining)throw runtime_error(RuntimeError::allocation_limit,values.location);values.remaining-=count;}
};
bool nil(const Object& value){return !value || value->nil;}
void require(const Object& value,Values& values){if(nil(value))throw runtime_error(RuntimeError::nil_reference,values.location);}
void require_labels(const Object& value,Values& values,std::string_view name="labels"){
    if(nil(value))throw Error("E_ARGUMENT",values.location,"Argument \""+std::string(name)+"\" cannot be nil","Аргумент \""+std::string(name)+"\" не может быть nil");
}
template<class Key> const Key& key(const Value& value,Work& work){
    work.step();
    if constexpr(std::is_same_v<Key,std::u16string>){if(std::holds_alternative<NilString>(value))throw runtime_error(RuntimeError::dictionary_nil_key,work.values.location);const auto& text=std::get<Key>(value);work.step(text.size());return text;}
    else return std::get<Key>(value);
}
template<class Key> std::u16string key_text(const Key& value){if constexpr(std::is_same_v<Key,std::u16string>)return value;else return from_utf8(std::to_string(value));}
template<class Key> Value encode(Work& work,Type array,Type result_type,const Object& labels,const std::shared_ptr<Cell>& classes){
    require_labels(labels,work.values);std::unordered_map<Key,std::int32_t> mapping;std::vector<const Value*> ordered;
    for(const auto& item:labels->items){const auto& value=key<Key>(item->value,work);if(!mapping.contains(value)){work.allocate(2);mapping.emplace(value,static_cast<std::int32_t>(ordered.size()));ordered.push_back(&item->value);}}
    auto result=work.values.array(result_type,labels->items.size());
    for(std::size_t n=0;n<labels->items.size();++n)result->items[n]->value=mapping.at(key<Key>(labels->items[n]->value,work));
    if(classes){auto output=work.values.array(array,ordered.size());for(std::size_t n=0;n<ordered.size();++n){work.step();work.values.write(output->items[n],*ordered[n]);}work.values.write(classes,output);}
    return result;
}
template<class Key> Value transform(Work& work,Type result_type,const Object& labels,const Object& classes){
    require_labels(labels,work.values);
    if constexpr(std::is_same_v<Key,std::int32_t>)require_labels(classes,work.values,"classes");else require(classes,work.values);
    std::unordered_map<Key,std::int32_t> mapping;
    for(std::size_t n=0;n<classes->items.size();++n){const auto& value=key<Key>(classes->items[n]->value,work);if(!mapping.contains(value))work.allocate(1);mapping[value]=static_cast<std::int32_t>(n);}
    auto result=work.values.array(result_type,labels->items.size());
    for(std::size_t n=0;n<labels->items.size();++n){const auto& value=key<Key>(labels->items[n]->value,work);const auto found=mapping.find(value);if(found==mapping.end()){const auto text=key_text(value);throw Error("E_ML",work.values.location,"Unknown class value \""+to_utf8(text)+"\" in TransformLabels","Неизвестное значение класса \""+to_utf8(text)+"\" при преобразовании меток");}result->items[n]->value=found->second;}
    return result;
}
}
std::vector<Type> ml_label_parameters(const Program& p,Type array,ArrayOperation method){
    if(ml_label_reference(method,1))return {array,reference_type(array)};
    if(method==ArrayOperation::ml_transform_labels || method==ArrayOperation::ml_transform_labels_int)return {array,array};
    if(method==ArrayOperation::ml_decode_labels)return {array,array_type(p,Type::string)};
    return {array};
}
bool ml_label_signature(const Program& p,Type array,Type result,ArrayOperation method){
    if(!ml_label_operation(method))return false;
    const bool integers=method==ArrayOperation::ml_encode_labels_int || method==ArrayOperation::ml_transform_labels_int || method==ArrayOperation::ml_decode_labels;
    const bool strings=method==ArrayOperation::ml_unique_labels || method==ArrayOperation::ml_decode_labels;
    if(!array_of(p,array,integers ? Type::integer : Type::string) || !array_of(p,result,strings ? Type::string : Type::integer))return false;
    return method!=ArrayOperation::ml_decode_labels || array_type(p,Type::string)!=Type::invalid;
}
Value ml_label_invoke(Values& values,Type array,Type result_type,ArrayOperation method,std::span<const Value> arguments,const ExecutionOptions& options){
    Work work{values,options};work.step();const auto source=std::get<Object>(arguments[0]);
    if(method==ArrayOperation::ml_encode_labels || method==ArrayOperation::ml_encode_labels_classes)return encode<std::u16string>(work,array,result_type,source,arguments.size()==2 ? std::get<std::shared_ptr<Cell>>(arguments[1]) : std::shared_ptr<Cell>{});
    if(method==ArrayOperation::ml_encode_labels_int)return encode<std::int32_t>(work,array,result_type,source,std::get<std::shared_ptr<Cell>>(arguments[1]));
    if(method==ArrayOperation::ml_transform_labels)return transform<std::u16string>(work,result_type,source,std::get<Object>(arguments[1]));
    if(method==ArrayOperation::ml_transform_labels_int)return transform<std::int32_t>(work,result_type,source,std::get<Object>(arguments[1]));
    require(source,values);
    if(method==ArrayOperation::ml_decode_labels){
        const auto classes=std::get<Object>(arguments[1]);auto result=values.array(result_type,source->items.size());
        for(std::size_t n=0;n<source->items.size();++n){work.step();const auto index=std::get<std::int32_t>(source->items[n]->value);require(classes,values);
            if(index<0 || static_cast<std::size_t>(index)>=classes->items.size()){const auto i=std::to_string(index),length=std::to_string(classes->items.size());throw Error("E_ML",values.location,"Label index "+i+" is out of range [0, "+length+")","Индекс метки "+i+" вне диапазона [0, "+length+")");}
            values.write(result->items[n],classes->items[static_cast<std::size_t>(index)]->value);
        }return result;
    }
    std::unordered_set<std::optional<std::u16string>> seen;std::vector<const Value*> ordered;
    for(const auto& item:source->items){work.step();std::optional<std::u16string> text;if(!std::holds_alternative<NilString>(item->value)){text=std::get<std::u16string>(item->value);work.step(text->size());}if(!seen.contains(text)){work.allocate(2);seen.emplace(std::move(text));ordered.push_back(&item->value);}}
    auto result=values.array(result_type,ordered.size());for(std::size_t n=0;n<ordered.size();++n){work.step();values.write(result->items[n],*ordered[n]);}return result;
}
}
