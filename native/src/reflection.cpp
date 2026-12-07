#include "object_payload.hpp"
#include "reflection.hpp"
#include "countries.hpp"
#include "interfaces.hpp"
#include "enumeration.hpp"
#include "runtime_values.hpp"
#include "scalar_serialization.hpp"
#include "type_names.hpp"
#include "grouping.hpp"
#include "vector_binding.hpp"
#include "matrix_binding.hpp"
#include "optional_attribute.hpp"
#include "value_hash.hpp"
#include "equality.hpp"
#include "record_value.hpp"
#include "drawing_point.hpp"
#include <set>
#include <tuple>
#include <limits>
#include <algorithm>
#include <type_traits>
#include <cmath>
#include <bit>

namespace abc {
namespace {
constexpr std::array<std::u16string_view,4> property_names{u"Название",u"Столица",u"Население",u"Континент"};
constexpr std::array<Type,4> property_types{Type::string,Type::string,Type::integer,Type::string};
constexpr std::array<std::int32_t,4> attribute_numbers{1,2,4,3};

Type named_type(const std::vector<TypeInfo>& types,std::string_view name) {
    for(std::size_t i=0;i<types.size();++i)if(types[i].name==name)return static_cast<Type>(64+i);
    return Type::invalid;
}
Type array_type(const std::vector<TypeInfo>& types,Type element) {
    for(std::size_t i=0;i<types.size();++i){
        const auto& shape=types[i];
        if(shape.kind==CompoundKind::array && shape.rank==1 && shape.element==element)return static_cast<Type>(64+i);
    }
    return Type::invalid;
}
[[noreturn]] void unsupported(SourceLocation location) {
    throw Error("E_UNSUPPORTED",location,"Property reflection for this type is not implemented",
        "Отражение свойств этого типа ещё не перенесено");
}
ReflectedType descriptor(Values& values,const Value& value) {
    const auto result=std::get<ReflectedType>(value);
    if(result.target==Type::invalid)throw runtime_error(RuntimeError::nil_reference,values.location);
    return result;
}
struct ReflectedProperty:PropertyMetadata {bool static_member=false;};
Type metadata_type(Type type) {return short_string(type) ? Type::string : type;}
std::vector<ReflectedProperty> properties(Values& values,Type type) {
    std::vector<ReflectedProperty> result;
    std::set<std::tuple<std::string,Type,std::vector<Type>>> signatures;
    const auto append=[&](const PropertyMetadata& metadata,bool static_member=false,bool include=true){
        const auto& name=metadata.display_name.empty() ? metadata.name : metadata.display_name;
        auto indices=metadata.indices;
        for(auto& index:indices)index=metadata_type(index);
        if(!signatures.emplace(name,metadata_type(metadata.type),std::move(indices)).second)return;
        if(!include || metadata.access!=MemberAccess::public_member)return;
        result.push_back({metadata,static_member});
    };
    std::size_t depth=0;
    for(auto current=type;current!=Type::invalid;current=class_parent(values.program.types,current)){
        if(++depth>values.program.types.size())throw runtime_error(RuntimeError::invalid_bytecode,values.location);
        const auto& shape=type_info(values.program,current);
        if(shape.kind==CompoundKind::boxed_object)break;
        if(grouping_interface_type(shape)){PropertyMetadata metadata;metadata.owner=current;metadata.name="key";metadata.display_name="Key";metadata.type=grouping_key_type(shape);append(metadata);break;}
        if(shape.kind!=CompoundKind::object_class && !drawing_point_type(shape))unsupported(values.location);
        if(shape.name==country_class_name){
            const auto attribute=named_type(values.program.types,country_attribute_name);
            for(std::size_t index=0;index<property_names.size();++index){
                PropertyMetadata metadata;
                metadata.owner=current;
                metadata.type=property_types[index];
                metadata.name=to_utf8(property_names[index]);
                metadata.display_name=metadata.name;
                metadata.attributes.push_back({attribute,{attribute_numbers[index]}});
                append(metadata);
            }
            continue;
        }
        if(shape.name.starts_with('$') && !drawing_point_type(shape) && shape.name!=grouping_class_name && shape.name!=vector_class_name && shape.name!=matrix_class_name)unsupported(values.location);
        std::vector<std::pair<const PropertyMetadata*,bool>> declared;
        for(const auto& metadata:values.program.instance_properties)
            if(metadata.owner==current)declared.push_back({&metadata,false});
        for(const auto& metadata:values.program.static_properties)
            if(metadata.owner==current)declared.push_back({&metadata,true});
        std::stable_sort(declared.begin(),declared.end(),[](const auto& left,const auto& right){
            return left.first->declaration_order.value_or(std::numeric_limits<std::size_t>::max())
                <right.first->declaration_order.value_or(std::numeric_limits<std::size_t>::max());
        });
        for(const auto& [metadata,static_member]:declared)
            append(*metadata,static_member,!static_member || current==type);
    }
    return result;
}
std::shared_ptr<Aggregate> property(Values& values,Type owner,ReflectedType target,std::int32_t index) {
    const auto key=std::pair{target,index};
    if(auto cached=values.reflected_properties[key].lock())return cached;
    auto result=std::get<std::shared_ptr<Aggregate>>(values.zero(owner,true));
    result->items[0]->value=target;
    result->items[1]->value=index;
    values.reflected_properties[key]=result;
    return result;
}
auto parameter_cache_key(Values& values,ReflectedType target,std::int32_t index,std::int32_t position) {
    const auto serial=static_cast<std::uint64_t>(index)*16U+static_cast<unsigned>(position);
    if(serial>=INT32_MAX)throw runtime_error(RuntimeError::allocation_limit,values.location);
    // Nonnegative keys identify properties; negative keys identify their index parameters.
    return std::pair{target,-1-static_cast<std::int32_t>(serial)};
}
std::shared_ptr<Aggregate> parameter_info(Values& values,Type owner,ReflectedType target,std::int32_t index,std::int32_t position) {
    const auto key=parameter_cache_key(values,target,index,position);
    if(auto cached=values.reflected_properties[key].lock())return cached;
    auto result=std::get<std::shared_ptr<Aggregate>>(values.zero(owner,true));
    result->items[0]->value=target;result->items[1]->value=index;result->items[2]->value=position;
    values.reflected_properties[key]=result;
    return result;
}
const Aggregate& require_property(Values& values,const Value& value) {
    const auto& result=std::get<std::shared_ptr<Aggregate>>(value);
    if(!result || result->nil)throw runtime_error(RuntimeError::nil_reference,values.location);
    return *result;
}
std::u16string property_signature_type(Values& values,Type type,const ExecutionOptions& options) {
    type=metadata_type(type);
    auto root=type;
    std::u16string suffix;
    while(compound(root) && type_info(values.program,root).kind==CompoundKind::array){
        const auto& array=type_info(values.program,root);
        suffix=(array.rank==2 ? u"[,]" : u"[]")+suffix;
        root=array.element;
    }
    if(scalar(root) && !string_type(root)){
        const auto name=reflected_type_property(values.program,{root},TypeOperation::name,values.location,options);
        return string_text(name)+suffix;
    }
    return reflected_type_text(values.program,{type},values.location,options);
}
bool primitive_index_type(Type type) {
    switch(type){
    case Type::boolean:case Type::character:case Type::shortint:case Type::byte:
    case Type::smallint:case Type::word:case Type::integer:case Type::longword:
    case Type::int64:case Type::uint64:case Type::single:case Type::real:return true;
    default:return false;
    }
}
bool primitive_index_widen(Type from,Type to) {
    if(!primitive_index_type(from) || !primitive_index_type(to))return false;
    if(from==Type::character)return from==to || to==Type::word || to==Type::integer || to==Type::longword
        || to==Type::int64 || to==Type::uint64 || to==Type::single || to==Type::real;
    if(to==Type::character)return from==Type::byte || from==Type::word;
    return can_widen(from,to);
}
Value primitive_index_value(Type type,const Value& value,SourceLocation location) {
    return std::visit([&](const auto& number)->Value{
        using Number=std::decay_t<decltype(number)>;
        if constexpr(std::is_arithmetic_v<Number>){
            switch(type){
            case Type::character:return static_cast<char16_t>(number);
            case Type::shortint:return static_cast<std::int8_t>(number);
            case Type::byte:return static_cast<std::uint8_t>(number);
            case Type::smallint:return static_cast<std::int16_t>(number);
            case Type::word:return static_cast<std::uint16_t>(number);
            case Type::integer:return static_cast<std::int32_t>(number);
            case Type::longword:return static_cast<std::uint32_t>(number);
            case Type::int64:return static_cast<std::int64_t>(number);
            case Type::uint64:return static_cast<std::uint64_t>(number);
            case Type::single:return static_cast<float>(number);
            case Type::real:return static_cast<double>(number);
            default:break;
            }
        }
        throw runtime_error(RuntimeError::invalid_bytecode,location);
    },value);
}
struct IndexLookupWork {
    Values& values;const ExecutionOptions& options;std::uint64_t used=0;
    void step(){
        if(used>=options.instruction_limit)throw runtime_error(RuntimeError::instruction_limit,values.location);
        ++used;
        if(options.cancelled && options.cancelled())throw runtime_error(RuntimeError::cancelled,values.location);
    }
};
Type reduced_array_element(const Program& program,Type type) {
    type=metadata_type(type);
    if(enumeration(program,type))return Type::integer;
    switch(type){
    case Type::shortint:case Type::byte:return Type::byte;
    case Type::smallint:case Type::word:return Type::word;
    case Type::integer:case Type::longword:return Type::integer;
    case Type::int64:case Type::uint64:return Type::int64;
    default:return type;
    }
}
bool reference_array_element(const Program& program,Type type) {
    type=metadata_type(type);
    if(type==Type::string || type==Type::text_file || type==Type::type_descriptor)return true;
    if(!compound(type))return false;
    const auto kind=type_info(program,type).kind;
    return kind!=CompoundKind::record && kind!=CompoundKind::enumeration && kind!=CompoundKind::typed_pointer;
}
bool lookup_index_compatible(IndexLookupWork& work,ReflectedType input,Type target) {
    work.step();auto& values=work.values;
    input.target=metadata_type(input.target);target=metadata_type(target);
    if(input.target==target)return true;
    if(compound(target) && type_info(values.program,target).kind==CompoundKind::boxed_object)return true;
    if(input.implementation)return class_reference_compatible(values.program.types,input.target,target)
        || interface_compatible(values.program.types,input.target,target);
    if(primitive_index_widen(input.target,target))return true;
    if(compound(target) && scalar(input.target)){
        const auto& shape=type_info(values.program,target);
        if((shape.kind==CompoundKind::comparable_interface || shape.kind==CompoundKind::equatable_interface)
            && shape.element==input.target)return true;
    }
    if(interface_compatible(values.program.types,input.target,target))return true;
    if(compound(target) && compound(input.target)
        && type_info(values.program,target).kind==CompoundKind::array && type_info(values.program,input.target).kind==CompoundKind::array){
        auto from=input.target,to=target;std::set<std::pair<Type,Type>> seen;
        for(;;){
            work.step();
            if(!seen.emplace(from,to).second)throw runtime_error(RuntimeError::invalid_bytecode,values.location);
            const auto& source=type_info(values.program,from);const auto& destination=type_info(values.program,to);
            if(source.rank!=destination.rank)return false;
            from=metadata_type(source.element);to=metadata_type(destination.element);
            if(from==to)return true;
            if(reduced_array_element(values.program,from)==reduced_array_element(values.program,to))return true;
            if(!reference_array_element(values.program,from) || !reference_array_element(values.program,to))return false;
            if(compound(from) && compound(to) && type_info(values.program,from).kind==CompoundKind::array
                && type_info(values.program,to).kind==CompoundKind::array)continue;
            return lookup_index_compatible(work,{from},to);
        }
    }
    return false;
}
std::vector<ReflectedType> lookup_indices(Values& values,const Value& value,const ExecutionOptions& options) {
    const auto& array=std::get<std::shared_ptr<Aggregate>>(value);
    if(!array || array->nil)throw Error("E_ARGUMENT",values.location,"Property index type filter cannot be null",
        "Массив типов индексов в фильтре свойства не может быть nil");
    if(array->items.size()>options.instruction_limit)throw runtime_error(RuntimeError::instruction_limit,values.location);
    std::vector<ReflectedType> result;result.reserve(std::min<std::size_t>(14,array->items.size()));
    for(std::size_t index=0;index<array->items.size();++index){
        if(options.cancelled && options.cancelled())throw runtime_error(RuntimeError::cancelled,values.location);
        const auto type=std::get<ReflectedType>(array->items[index]->value);
        if(type.target==Type::invalid)throw Error("E_ARGUMENT",values.location,"Property index type cannot be null",
            "Тип индекса в фильтре свойства не может быть nil");
        if(!reflected_type_valid(values.program,type))throw runtime_error(RuntimeError::invalid_bytecode,values.location);
        if(index<15)result.push_back(type);
    }
    return result;
}
bool lookup_more_specific(IndexLookupWork& work,const PropertyMetadata& candidate,const PropertyMetadata& current,std::span<const ReflectedType> inputs) {
    int preference=0;
    for(std::size_t index=0;index<candidate.indices.size();++index){
        const auto left=metadata_type(candidate.indices[index]),right=metadata_type(current.indices[index]);
        if(left==right)continue;
        int next=0;
        if(inputs[index]==ReflectedType{left})next=1;
        else if(inputs[index]==ReflectedType{right})next=-1;
        else {
            const auto left_to_right=lookup_index_compatible(work,{left},right);
            const auto right_to_left=lookup_index_compatible(work,{right},left);
            next=left_to_right==right_to_left ? 0 : left_to_right ? 1 : -1;
        }
        if(next && preference && next!=preference)return false;
        if(next)preference=next;
    }
    return preference==1;
}
Value property_argument(Values& values,Type type,const Value& value) {
    const auto& types=values.program.types;
    if(compound(type) && type_info(values.program,type).kind==CompoundKind::boxed_object)return value;
    const auto& boxed=std::get<std::shared_ptr<Aggregate>>(value);
    if(!boxed || boxed->nil)return short_string(type) ? Value{NilString{}} : values.zero(type,false,true);
    if(boxed->items.empty())throw runtime_error(RuntimeError::invalid_bytecode,values.location);
    const auto& item=*boxed->items[0];
    if(metadata_type(item.type)==metadata_type(type))return values.copy(item.value);
    if(valid_class_ancestry(types,type) && class_reference_compatible(types,item.type,type))return item.value;
    if(compound(type) && interface_kind(type_info(values.program,type))
        && interface_cast_valid(values.program,item.type,type,true)){
        try{return interface_cast(values,item.type,type,true,item.value);}
        catch(const Error& error){if(error.code!="E_CAST")throw;}
    }
    const auto source_enum=enumeration(values.program,item.type),target_enum=enumeration(values.program,type);
    const auto from=source_enum ? Type::integer : item.type,to=target_enum ? Type::integer : type;
    if(primitive_index_widen(from,to)){
        const auto input=source_enum ? Value{std::get<EnumValue>(item.value).value} : item.value;
        auto converted=primitive_index_value(to,input,values.location);
        return target_enum ? Value{EnumValue{type,std::get<std::int32_t>(converted)}} : std::move(converted);
    }
    if(compound(type) && compound(item.type) && type_info(values.program,type).kind==CompoundKind::array
        && type_info(values.program,item.type).kind==CompoundKind::array)
        throw Error("E_UNSUPPORTED",values.location,"Array covariance for property arguments is not implemented",
            "Ковариантность массивов в аргументах свойств ещё не перенесена");
    throw Error("E_ARGUMENT",values.location,"Property argument has an incompatible type",
        "Аргумент свойства имеет несовместимый тип");
}
std::vector<Value> index_arguments(Values& values,const PropertyMetadata& member,const Value* indices_value) {
    const auto indices=indices_value ? std::get<std::shared_ptr<Aggregate>>(*indices_value) : nullptr;
    const auto count=indices && !indices->nil ? indices->items.size() : 0;
    if(count!=member.indices.size())
        throw Error("E_ARGUMENT",values.location,"Incorrect number of property index arguments",
            "Неверное число аргументов индекса свойства");
    std::vector<Value> result;result.reserve(count+1);
    for(std::size_t index=0;index<count;++index)
        result.push_back(property_argument(values,member.indices[index],indices->items[index]->value));
    return result;
}
const Cell& property_target(Values& values,const PropertyMetadata& member,const Value& value) {
    const auto& boxed=std::get<std::shared_ptr<Aggregate>>(value);
    if(!boxed || boxed->nil || boxed->items.empty())
        throw Error("E_TARGET",values.location,"A property requires an object instance","Для свойства требуется экземпляр объекта");
    const auto& input=*boxed->items.front();
    bool compatible=input.type==member.owner || class_reference_compatible(values.program.types,input.type,member.owner);
    if(!compatible && grouping_interface_type(type_info(values.program,member.owner)))if(const auto instance=std::get_if<std::shared_ptr<Aggregate>>(&input.value);instance && *instance && !(*instance)->nil)compatible=interface_compatible(values.program.types,(*instance)->type,member.owner);
    if(!compatible)
        throw Error("E_TARGET",values.location,"Object does not match the property declaring type",
            "Тип объекта не соответствует типу, объявляющему свойство");
    return input;
}
void initialize_property_owner(Values& values,const ReflectedProperty& member) {
    if(member.static_member)for(const auto& owner:values.program.static_classes)if(owner.owner==member.owner){
        (void)values.invoke(owner.initializer,{});
        break;
    }
}
Value read_property(Values& values,const ReflectedProperty& member,Type result,
    std::span<const Value> receiver={},Type actual=Type::invalid) {
    const auto& types=values.program.types;
    if(!values.invoke)throw runtime_error(RuntimeError::invalid_bytecode,values.location);
    if(!scalar(member.type) && member.type!=Type::type_descriptor && !nrbf_array_type(types,member.type)
        && !native_object_payload(types,member.type) && !valid_class_ancestry(types,member.type)
        && !(compound(member.type) && type_info(values.program,member.type).kind==CompoundKind::boxed_object))
        unsupported(values.location);
    initialize_property_owner(values,member);
    const auto target=member.static_member ? *member.getter
        : virtual_method_target(values.program,*member.getter,actual,values.location);
    auto value=values.invoke(target,receiver);
    if(compound(member.type) && type_info(values.program,member.type).kind==CompoundKind::boxed_object)return value;
    return values.box_value(result,metadata_type(member.type),std::move(value));
}
}

TypeInfo reflection_enum_type(std::string_view name) {
    if(!native_reflection_enum(name))throw std::logic_error("Unknown native reflection enumeration");
    TypeInfo result{std::string(name),CompoundKind::enumeration,Type::integer,{}};
    if(name==member_types_type_name){
        result.display_name="MemberTypes";result.enum_flags=true;
        result.enum_members={{"constructor","Constructor",1},{"event","Event",2},{"field","Field",4},{"method","Method",8},
            {"property","Property",16},{"typeinfo","TypeInfo",32},{"custom","Custom",64},{"nestedtype","NestedType",128},{"all","All",191}};
        return result;
    }
    if(name==property_attributes_type_name){
        result.display_name="PropertyAttributes";result.enum_flags=true;
        result.enum_members={{"none","None",0},{"specialname","SpecialName",512},{"rtspecialname","RTSpecialName",1024},
            {"hasdefault","HasDefault",4096},{"reserved2","Reserved2",8192},{"reserved3","Reserved3",16384},
            {"reserved4","Reserved4",32768},{"reservedmask","ReservedMask",62464}};
        return result;
    }
    result.display_name="ParameterAttributes";result.enum_flags=true;
    result.enum_members={{"none","None",0},{"in","In",1},{"out","Out",2},{"lcid","Lcid",4},
        {"retval","Retval",8},{"optional","Optional",16},{"hasdefault","HasDefault",4096},
        {"hasfieldmarshal","HasFieldMarshal",8192},{"reserved3","Reserved3",16384},
        {"reserved4","Reserved4",32768},{"reservedmask","ReservedMask",61440}};
    return result;
}
bool reflection_enum_shape(const TypeInfo& shape) {
    if(!native_reflection_enum(shape.name))return false;
    const auto expected=reflection_enum_type(shape.name);
    return shape.kind==expected.kind && shape.element==expected.element && shape.key==Type::invalid
        && shape.fields.empty() && !shape.abstract_class && shape.display_name==expected.display_name
        && shape.enum_flags && std::ranges::equal(shape.enum_members,expected.enum_members,[](const auto& left,const auto& right){
            return left.name==right.name && left.text==right.text && left.value==right.value;
        });
}
TypeInfo member_info_class() {
    TypeInfo result{std::string(member_info_class_name),CompoundKind::object_class,Type::invalid,{}};
    result.display_name="System.Reflection.MemberInfo";
    result.abstract_class=true;
    return result;
}
bool member_info_shape(const TypeInfo& shape) {
    return shape.name==member_info_class_name && shape.kind==CompoundKind::object_class
        && shape.element==Type::invalid && shape.key==Type::invalid && shape.abstract_class
        && shape.display_name=="System.Reflection.MemberInfo" && shape.fields.empty();
}
TypeInfo property_info_class(Type parent) {
    TypeInfo result{std::string(property_info_class_name),CompoundKind::object_class,Type::invalid,
        {{"$owner",Type::type_descriptor,false,MemberAccess::private_member},
         {"$index",Type::integer,false,MemberAccess::private_member}}};
    result.display_name="System.Reflection.PropertyInfo";
    result.key=parent;
    result.abstract_class=true;
    return result;
}
bool property_info_shape(const std::vector<TypeInfo>& types,const TypeInfo& shape) {
    if(!compound(shape.key) || static_cast<unsigned>(shape.key)-64U>=types.size()
        || !member_info_shape(types[static_cast<unsigned>(shape.key)-64U]))return false;
    const auto expected=property_info_class(shape.key);
    return shape.name==expected.name && shape.kind==expected.kind && shape.element==Type::invalid
        && shape.abstract_class && shape.display_name==expected.display_name
        && shape.fields.size()==expected.fields.size()
        && std::ranges::equal(shape.fields,expected.fields,[](const auto& left,const auto& right){
            return left.name==right.name && left.type==right.type && left.access==right.access && !left.global;
        });
}
TypeInfo parameter_info_class() {
    TypeInfo result{std::string(parameter_info_class_name),CompoundKind::object_class,Type::invalid,
        {{"$owner",Type::type_descriptor,false,MemberAccess::private_member},
         {"$index",Type::integer,false,MemberAccess::private_member},
         {"$position",Type::integer,false,MemberAccess::private_member}}};
    result.display_name="System.Reflection.ParameterInfo";
    return result;
}
bool parameter_info_shape(const TypeInfo& shape) {
    const auto expected=parameter_info_class();
    return shape.name==expected.name && shape.kind==expected.kind && shape.element==Type::invalid
        && shape.key==Type::invalid && !shape.abstract_class && shape.display_name==expected.display_name
        && shape.fields.size()==expected.fields.size()
        && std::ranges::equal(shape.fields,expected.fields,[](const auto& left,const auto& right){
            return left.name==right.name && left.type==right.type && left.access==right.access && !left.global;
        });
}

bool parameter_default_valid(const Program& program,const Parameter& parameter) {
    if(!parameter.reflected_default)return true;
    if(!valid_value_type(program,parameter.type) || parameter.by_reference || parameter.read_only || parameter.variadic)return false;
    const auto& value=*parameter.reflected_default;
    if(std::holds_alternative<NilString>(value)){
        if(string_type(parameter.type) || parameter.type==Type::type_descriptor || parameter.type==Type::text_file)return true;
        if(!compound(parameter.type))return false;
        const auto kind=type_info(program,parameter.type).kind;
        return kind!=CompoundKind::record && kind!=CompoundKind::enumeration && kind!=CompoundKind::fixed_array && kind!=CompoundKind::new_set;
    }
    const auto actual=value_type(value);
    if(!primitive_index_type(actual) && actual!=Type::string && !enumeration(program,actual))return false;
    if(const auto* text=std::get_if<std::u16string>(&value);text && text->size()>1'048'576)return false;
    if(const auto* number=std::get_if<double>(&value);number && !std::isfinite(*number))return false;
    if(const auto* number=std::get_if<float>(&value);number && !std::isfinite(*number))return false;
    if(compound(parameter.type) && type_info(program,parameter.type).kind==CompoundKind::boxed_object)
        return !enumeration(program,actual);
    return actual==parameter.type || (actual==Type::string && string_type(parameter.type));
}

void verify_property_metadata(const Program& program) {
    std::set<std::pair<Type,std::size_t>> declaration_order;
    const auto check_attributes=[&](const PropertyMetadata& property){
        if(property.declaration_order && !declaration_order.emplace(property.owner,*property.declaration_order).second)
            throw Error("E_BYTECODE",{},"Duplicate property declaration order","Повторяющийся порядок объявления свойств");
        std::set<Type> seen;
        for(const auto& attribute:property.attributes){
            if(!compound(attribute.type) || !valid_value_type(program,attribute.type)
                || type_info(program,attribute.type).name!=country_attribute_name
                || !countries_class_shape(program.types,type_info(program,attribute.type))
                || attribute.arguments.size()!=1 || !std::holds_alternative<std::int32_t>(attribute.arguments[0])
                || !seen.insert(attribute.type).second)
                throw Error("E_BYTECODE",{},"Invalid property attribute metadata","Недопустимые метаданные атрибута свойства");
        }
    };
    for(const auto& property:program.static_properties)check_attributes(property);
    std::set<std::pair<Type,std::string>> seen;
    std::set<Type> defaults;
    for(const auto& property:program.instance_properties){
        if(!compound(property.owner) || !valid_value_type(program,property.owner))
            throw Error("E_BYTECODE",{},"Invalid property owner","Недопустимый владелец свойства");
        const auto& owner=type_info(program,property.owner);
        if((owner.kind!=CompoundKind::object_class && !(owner.kind==CompoundKind::record && owner.native_record==NativeRecord::none))
            || property.name.empty() || !valid_value_type(program,property.type)
            || !valid_member_access(property.access) || (!property.getter && !property.setter)
            || property.indices.size()>14 || !seen.emplace(property.owner,property.name).second
            || (property.default_indexer && !defaults.insert(property.owner).second))
            throw Error("E_BYTECODE",{},"Invalid instance property metadata","Недопустимые метаданные свойства экземпляра");
        for(auto index:property.indices)if(!valid_value_type(program,index))
            throw Error("E_BYTECODE",{},"Invalid property index type","Недопустимый тип индекса свойства");
        const auto check_accessor=[&](std::size_t id,bool setter){
            if(id>=program.routines.size())throw Error("E_BYTECODE",{},"Invalid property accessor","Недопустимый метод свойства");
            const auto& routine=program.routines[id];
            if((routine.owner!=property.owner && !class_reference_compatible(program.types,property.owner,routine.owner))
                || routine.constructor || !routine.captures.empty() || routine.result!=(setter ? Type::unit : property.type)
                || routine.parameters.size()!=property.indices.size()+(setter ? 2U : 1U)
                || routine.parameters[0].type!=routine.owner || routine.parameters[0].variadic
                || routine.parameters[0].by_reference!=(owner.kind==CompoundKind::record))
                throw Error("E_BYTECODE",{},"Invalid instance property accessor signature","Недопустимая сигнатура метода свойства экземпляра");
            for(std::size_t index=1;index<routine.parameters.size();++index){
                const auto expected=index<=property.indices.size() ? property.indices[index-1] : property.type;
                const auto& parameter=routine.parameters[index];
                if(parameter.type!=expected || parameter.by_reference || parameter.variadic)
                    throw Error("E_BYTECODE",{},"Invalid property accessor parameter","Недопустимый параметр метода свойства");
            }
        };
        if(property.getter)check_accessor(*property.getter,false);
        if(property.setter)check_accessor(*property.setter,true);
        check_attributes(property);
    }
}

std::optional<ReflectionSignature> reflection_signature(const std::vector<TypeInfo>& types,Type owner,ReflectionMethod method) {
    if(!compound(owner) || static_cast<unsigned>(owner)-64U>=types.size())return {};
    using M=ReflectionMethod;
    if(method==M::class_default_equals || method==M::class_default_hash){
        const auto& shape=types[static_cast<unsigned>(owner)-64U];
        if(shape.kind!=CompoundKind::object_class && !(shape.kind==CompoundKind::record && shape.native_record==NativeRecord::none))return {};
        if(shape.kind==CompoundKind::record && method==M::class_default_hash)return {};
        if(shape.kind==CompoundKind::record && !supported_record_base_fields(types,shape))return {};
        if(method==M::class_default_hash)return ReflectionSignature{{owner},Type::integer};
        const auto object=named_type(types,"object");
        if(object==Type::invalid || types[static_cast<unsigned>(object)-64U].kind!=CompoundKind::boxed_object)return {};
        return ReflectionSignature{{owner,object},Type::boolean};
    }
    if(method==M::object_equals || method==M::object_hash){
        if(types[static_cast<unsigned>(owner)-64U].kind!=CompoundKind::boxed_object)return {};
        return method==M::object_equals ? ReflectionSignature{{owner,owner},Type::boolean}
            : ReflectionSignature{{owner},Type::integer};
    }
    if(method==M::metadata_equals || method==M::metadata_hash){
        const auto& shape=types[static_cast<unsigned>(owner)-64U];
        if(!parameter_info_shape(shape) && !member_info_shape(shape) && !property_info_shape(types,shape))return {};
        if(method==M::metadata_hash)return ReflectionSignature{{owner},Type::integer};
        const auto object=named_type(types,"object");
        if(object==Type::invalid || types[static_cast<unsigned>(object)-64U].kind!=CompoundKind::boxed_object)return {};
        return ReflectionSignature{{owner,object},Type::boolean};
    }
    if(parameter_info_shape(types[static_cast<unsigned>(owner)-64U])){
        if(method==M::attributes || method==M::attributes_typed || method==M::is_defined){
            const auto object=named_type(types,"object"),objects=array_type(types,object),optional=named_type(types,optional_attribute_name);
            if(object==Type::invalid || types[static_cast<unsigned>(object)-64U].kind!=CompoundKind::boxed_object || objects==Type::invalid
                || optional==Type::invalid || !optional_attribute_shape(types,types[static_cast<unsigned>(optional)-64U]))return {};
            if(method==M::attributes)return ReflectionSignature{{owner,Type::boolean},objects};
            return ReflectionSignature{{owner,Type::type_descriptor,Type::boolean},method==M::is_defined ? Type::boolean : objects};
        }
        if(method==M::name || method==M::to_string)return ReflectionSignature{{owner},Type::string};
        if(method==M::parameter_type)return ReflectionSignature{{owner},Type::type_descriptor};
        if(method==M::parameter_position)return ReflectionSignature{{owner},Type::integer};
        if(method==M::parameter_in || method==M::parameter_out || method==M::parameter_optional || method==M::parameter_has_default || method==M::parameter_retval)
            return ReflectionSignature{{owner},Type::boolean};
        if(method==M::parameter_attributes){
            const auto flags=named_type(types,parameter_attributes_type_name);
            if(flags!=Type::invalid && reflection_enum_shape(types[static_cast<unsigned>(flags)-64U]))return ReflectionSignature{{owner},flags};
            return {};
        }
        if(method==M::parameter_default || method==M::parameter_raw_default){
            const auto object=named_type(types,"object"),missing=named_type(types,"$system.dbnull");
            if(object!=Type::invalid && types[static_cast<unsigned>(object)-64U].kind==CompoundKind::boxed_object
                && missing!=Type::invalid && database_null_type(types[static_cast<unsigned>(missing)-64U]))
                return ReflectionSignature{{owner},object};
            return {};
        }
        if(method==M::parameter_member){
            const auto member=named_type(types,member_info_class_name);
            if(member!=Type::invalid && member_info_shape(types[static_cast<unsigned>(member)-64U]))
                return ReflectionSignature{{owner},member};
        }
        return {};
    }
    if(member_info_shape(types[static_cast<unsigned>(owner)-64U])){
        switch(method){
        case M::name:case M::declaring_type:case M::reflected_type:case M::to_string:
        case M::attributes:case M::attributes_typed:case M::is_defined:case M::member_type:{
            auto signature=reflection_signature(types,named_type(types,property_info_class_name),method);
            if(signature)signature->parameters[0]=owner;
            return signature;
        }
        default:return {};
        }
    }
    if(!property_info_shape(types,types[static_cast<unsigned>(owner)-64U]))return {};
    const auto object=named_type(types,"object");
    const auto objects=array_type(types,object);
    const auto properties=array_type(types,owner);
    const auto attribute=named_type(types,country_attribute_name);
    if(object==Type::invalid || types[static_cast<unsigned>(object)-64U].kind!=CompoundKind::boxed_object
        || objects==Type::invalid || properties==Type::invalid || attribute==Type::invalid
        || !countries_class_shape(types,types[static_cast<unsigned>(attribute)-64U]))return {};
    switch(method){
    case M::get_property:return ReflectionSignature{{Type::type_descriptor,Type::string},owner};
    case M::get_property_typed:return ReflectionSignature{{Type::type_descriptor,Type::string,Type::type_descriptor},owner};
    case M::get_property_indices:case M::get_property_typed_indices:{
        const auto index_types=array_type(types,Type::type_descriptor);
        if(index_types==Type::invalid)return {};
        if(method==M::get_property_indices)return ReflectionSignature{{Type::type_descriptor,Type::string,index_types},owner};
        return ReflectionSignature{{Type::type_descriptor,Type::string,Type::type_descriptor,index_types},owner};
    }
    case M::get_properties:return ReflectionSignature{{Type::type_descriptor},properties};
    case M::get_index_parameters:{
        const auto parameter=named_type(types,parameter_info_class_name);
        const auto parameters=array_type(types,parameter);
        if(parameter==Type::invalid || parameters==Type::invalid
            || !parameter_info_shape(types[static_cast<unsigned>(parameter)-64U]))return {};
        return ReflectionSignature{{owner},parameters};
    }
    case M::name:case M::to_string:return ReflectionSignature{{owner},Type::string};
    case M::property_type:case M::declaring_type:case M::reflected_type:return ReflectionSignature{{owner},Type::type_descriptor};
    case M::can_read:case M::can_write:case M::property_special:return ReflectionSignature{{owner},Type::boolean};
    case M::member_type:case M::property_attributes:{
        const auto flags=named_type(types,method==M::member_type ? member_types_type_name : property_attributes_type_name);
        if(flags!=Type::invalid && reflection_enum_shape(types[static_cast<unsigned>(flags)-64U]))return ReflectionSignature{{owner},flags};
        return {};
    }
    case M::get_value:return ReflectionSignature{{owner,object},object};
    case M::get_value_indexed:return ReflectionSignature{{owner,object,objects},object};
    case M::set_value:return ReflectionSignature{{owner,object,object},Type::unit};
    case M::set_value_indexed:return ReflectionSignature{{owner,object,object,objects},Type::unit};
    case M::attributes:return ReflectionSignature{{owner,Type::boolean},objects};
    case M::attributes_typed:return ReflectionSignature{{owner,Type::type_descriptor,Type::boolean},objects};
    case M::is_defined:return ReflectionSignature{{owner,Type::type_descriptor,Type::boolean},Type::boolean};
    case M::base_type:return ReflectionSignature{{Type::type_descriptor},Type::type_descriptor};
    case M::type_is_array:case M::type_is_pointer:case M::type_has_element:return ReflectionSignature{{Type::type_descriptor},Type::boolean};
    case M::type_is_value:case M::type_is_class:case M::type_is_interface:case M::type_is_primitive:case M::type_is_enum:
        return ReflectionSignature{{Type::type_descriptor},Type::boolean};
    case M::type_element:return ReflectionSignature{{Type::type_descriptor},Type::type_descriptor};
    case M::type_array_rank:return ReflectionSignature{{Type::type_descriptor},Type::integer};
    case M::type_is_generic:return ReflectionSignature{{Type::type_descriptor},Type::boolean};
    case M::type_generic_arguments:{const auto result=array_type(types,Type::type_descriptor);if(result==Type::invalid)return {};return ReflectionSignature{{Type::type_descriptor},result};}
    case M::attribute_equals:return ReflectionSignature{{named_type(types,system_attribute_name),object},Type::boolean};
    case M::attribute_hash:return ReflectionSignature{{named_type(types,system_attribute_name)},Type::integer};
    case M::attribute_default:return ReflectionSignature{{named_type(types,system_attribute_name)},Type::boolean};
    case M::attribute_type_id:return ReflectionSignature{{named_type(types,system_attribute_name)},object};
    case M::parameter_type:case M::parameter_position:case M::parameter_member:
    case M::parameter_in:case M::parameter_out:case M::parameter_optional:case M::parameter_has_default:
    case M::parameter_default:case M::parameter_raw_default:case M::parameter_attributes:case M::parameter_retval:return {};
    }
    return {};
}

Value reflection_invoke(Values& values,Type owner,ReflectionMethod method,std::span<const Value> arguments,const ExecutionOptions& options) {
    using M=ReflectionMethod;
    const auto& types=values.program.types;
    const auto signature=*reflection_signature(types,owner,method);
    if(method==M::class_default_equals || method==M::class_default_hash){
        const auto& self=require_property(values,arguments[0]);
        const bool record=type_info(values.program,owner).kind==CompoundKind::record;
        ValueHashWork work{values,options};
        if(method==M::class_default_hash)return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(std::hash<const void*>{}(&self)));
        const auto& other=std::get<std::shared_ptr<Aggregate>>(arguments[1]);
        if(!other || other->nil || other->items.empty())return false;
        if(record)return other->items[0]->type==owner && value_equal(work,arguments[0],other->items[0]->value,false);
        const auto* payload=std::get_if<std::shared_ptr<Aggregate>>(&other->items[0]->value);
        return payload && payload->get()==&self;
    }
    if(method==M::object_equals || method==M::object_hash){
        (void)require_property(values,arguments[0]);
        if(const auto result=object_identity_override(values,arguments[0],method==M::object_equals ? &arguments[1] : nullptr))return *result;
        return method==M::object_equals ? Value{equality_value(values,owner,arguments[0],arguments[1],options)}
            : Value{equality_hash(values,owner,arguments[0],options)};
    }
    if(method==M::metadata_equals || method==M::metadata_hash){
        const auto& receiver=require_property(values,arguments[0]);
        if(method==M::metadata_hash)return equality_hash(values,receiver.type,arguments[0],options);
        const auto object=signature.parameters[1];
        const auto boxed=values.box_value(object,receiver.type,arguments[0]);
        return equality_value(values,object,boxed,arguments[1],options);
    }
    if(parameter_info_shape(type_info(values.program,owner))){
        const auto& metadata=require_property(values,arguments[0]);
        const auto reflected=std::get<ReflectedType>(metadata.items[0]->value);
        const auto index=static_cast<std::size_t>(std::get<std::int32_t>(metadata.items[1]->value));
        const auto position=static_cast<std::size_t>(std::get<std::int32_t>(metadata.items[2]->value));
        if(!reflected_type_valid(values.program,reflected) || reflected.implementation || !compound(reflected.target))
            throw runtime_error(RuntimeError::invalid_bytecode,values.location);
        const auto members=properties(values,reflected.target);
        if(index>=members.size() || position>=members[index].indices.size())
            throw runtime_error(RuntimeError::invalid_bytecode,values.location);
        const auto& member=members[index];
        if(method==M::parameter_member)
            return property(values,named_type(types,property_info_class_name),reflected,static_cast<std::int32_t>(index));
        if(method==M::parameter_type)return ReflectedType{short_string(member.indices[position]) ? Type::string : member.indices[position]};
        if(method==M::parameter_position)return static_cast<std::int32_t>(position);
        const auto accessor=member.getter ? *member.getter : *member.setter;
        const auto& parameter=values.program.routines[accessor].parameters[position+(member.static_member ? 0U : 1U)];
        if(method==M::attributes || method==M::attributes_typed || method==M::is_defined){
            const auto optional=named_type(types,optional_attribute_name);
            bool matches=bool(parameter.reflected_default);
            if(method!=M::attributes){
                const auto filter=std::get<ReflectedType>(arguments[1]);
                if(filter.target==Type::invalid)throw Error("E_ARGUMENT",values.location,"Parameter attribute type filter cannot be null",
                    "Тип атрибута в фильтре параметра не может быть nil");
                matches=matches && !filter.implementation
                    && (filter.target==optional || class_reference_compatible(types,optional,filter.target));
            }
            if(method==M::is_defined)return matches;
            auto result=values.array(signature.result,0);
            if(matches){
                const auto object=type_info(values.program,signature.result).element;
                result->items.push_back(values.cell(object,values.box_value(object,optional,values.zero(optional,true))));
            }
            return result;
        }
        if(method==M::parameter_in || method==M::parameter_out || method==M::parameter_retval)return false;
        if(method==M::parameter_attributes)return EnumValue{signature.result,parameter.reflected_default ? 4112 : 0};
        if(method==M::parameter_optional || method==M::parameter_has_default)return bool(parameter.reflected_default);
        if(method==M::parameter_default || method==M::parameter_raw_default){
            if(!parameter.reflected_default){
                const auto missing=named_type(types,"$system.dbnull");
                return values.box_value(signature.result,missing,values.database_null(missing));
            }
            auto value=*parameter.reflected_default;
            if(std::holds_alternative<NilString>(value))return values.zero(signature.result);
            if(method==M::parameter_raw_default)
                if(const auto* enumeration_value=std::get_if<EnumValue>(&value))value=enumeration_value->value;
            const auto actual=value_type(value);
            return values.box_value(signature.result,actual,std::move(value));
        }
        const auto name=from_utf8(parameter.display_name.empty() ? values.program.locals[parameter.local].name : parameter.display_name);
        if(method==M::name)return name;
        if(method==M::to_string)return property_signature_type(values,member.indices[position],options)+u" "+name;
        throw runtime_error(RuntimeError::invalid_bytecode,values.location);
    }
    if(method>=M::attribute_equals && method<=M::attribute_type_id){
        const auto& receiver=std::get<std::shared_ptr<Aggregate>>(arguments[0]);
        if(!receiver || receiver->nil)throw runtime_error(RuntimeError::nil_reference,values.location);
        if(method==M::attribute_type_id)return values.box_value(signature.result,Type::type_descriptor,ReflectedType{receiver->type});
        if(method==M::attribute_default)return false;
        if(type_info(values.program,receiver->type).name==optional_attribute_name){
            if(method==M::attribute_hash){
                ValueHashWork work{values,options};
                return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(value_hash(work,Value{ReflectedType{receiver->type}})));
            }
            const auto& other=std::get<std::shared_ptr<Aggregate>>(arguments[1]);
            return other && !other->nil && !other->items.empty() && other->items[0]->type==receiver->type;
        }
        if(type_info(values.program,receiver->type).name!=country_attribute_name)
            throw Error("E_UNSUPPORTED",values.location,"Equality of this attribute type is not implemented",
                "Равенство атрибутов этого типа ещё не перенесено");
        if(method==M::attribute_hash)return receiver->items[0]->value;
        const auto& other=std::get<std::shared_ptr<Aggregate>>(arguments[1]);
        if(!other || other->nil || other->items.empty() || other->items[0]->type!=receiver->type)return false;
        const auto& attribute=std::get<std::shared_ptr<Aggregate>>(other->items[0]->value);
        return attribute && !attribute->nil && receiver->items[0]->value==attribute->items[0]->value;
    }
    if(method==M::type_is_generic || method==M::type_generic_arguments){
        const auto arguments_types=reflected_generic_arguments(values.program,descriptor(values,arguments[0]),values.location,options);
        if(method==M::type_is_generic){const auto target=descriptor(values,arguments[0]);const auto* shape=!target.implementation && compound(target.target) ? &type_info(values.program,target.target) : nullptr;return !arguments_types.empty() && !(shape && (shape->kind==CompoundKind::array || shape->kind==CompoundKind::typed_pointer));}
        auto result=values.array(signature.result,0);for(const auto type:arguments_types)result->items.push_back(values.cell(Type::type_descriptor,ReflectedType{type}));return result;
    }
    if(method>=M::type_is_value && method<=M::type_is_enum){
        const auto target=descriptor(values,arguments[0]);const auto type=metadata_type(target.target);
        const auto* shape=!target.implementation && compound(type) ? &type_info(values.program,type) : nullptr;
        const bool primitive=!target.implementation && (integer_type(type) || type==Type::single || type==Type::real
            || type==Type::boolean || type==Type::character);
        const bool enumeration=shape && shape->kind==CompoundKind::enumeration;
        const bool value=!target.implementation && (primitive || type==Type::big_integer || type==Type::unit
            || enumeration || (shape && shape->kind==CompoundKind::record));
        const bool interface_type=shape && (interface_kind(*shape) || shape->kind==CompoundKind::enumerator);
        if(method==M::type_is_value)return value;
        if(method==M::type_is_interface)return interface_type;
        if(method==M::type_is_primitive)return primitive;
        if(method==M::type_is_enum)return enumeration;
        // Framework Type.IsClass also reports true for pointer descriptors.
        // This flag must not be used as the array-reference covariance test.
        return !value && !interface_type;
    }
    if(method>=M::type_is_array && method<=M::type_array_rank){
        const auto target=descriptor(values,arguments[0]);
        const auto* shape=!target.implementation && compound(target.target) ? &type_info(values.program,target.target) : nullptr;
        const bool array=shape && shape->kind==CompoundKind::array;
        const bool pointer=shape && shape->kind==CompoundKind::typed_pointer;
        if(method==M::type_is_array)return array;
        if(method==M::type_is_pointer)return pointer;
        if(method==M::type_has_element)return array || pointer;
        if(method==M::type_element)return array || pointer ? ReflectedType{metadata_type(shape->element)} : ReflectedType{};
        if(!array)throw Error("E_ARGUMENT",values.location,"Type must be an array to obtain its rank","Для получения размерности тип должен быть массивом");
        return static_cast<std::int32_t>(shape->rank);
    }
    if(method==M::base_type){
        const auto target=descriptor(values,arguments[0]);
        if(grouping_metadata(values.program,target))return ReflectedType{named_type(types,"object")};
        if(target.implementation==property_info_runtime_implementation || target.implementation==parameter_info_runtime_implementation)
            return ReflectedType{target.target};
        if(target.implementation || !compound(target.target))unsupported(values.location);
        const auto& shape=type_info(values.program,target.target);
        // Interface inheritance is exposed through GetInterfaces, never BaseType.
        if(interface_kind(shape))return ReflectedType{};
        if(shape.kind==CompoundKind::boxed_object)return ReflectedType{};
        if(shape.kind!=CompoundKind::object_class)unsupported(values.location);
        return ReflectedType{shape.key==Type::invalid ? named_type(types,"object") : shape.key};
    }
    if(method==M::get_property || method==M::get_property_typed || method==M::get_property_indices
        || method==M::get_property_typed_indices || method==M::get_properties){
        const auto target=descriptor(values,arguments[0]);
        if(target.implementation || !compound(target.target))unsupported(values.location);
        const auto members=properties(values,target.target);
        if(method!=M::get_properties){
            if(std::holds_alternative<NilString>(arguments[1]))
                throw Error("E_ARGUMENT",values.location,"Property name cannot be null","Имя свойства не может быть nil");
            auto filter=method==M::get_property_typed || method==M::get_property_typed_indices
                ? std::optional{std::get<ReflectedType>(arguments[2])} : std::nullopt;
            if(method==M::get_property_typed_indices && filter->target==Type::invalid)filter.reset();
            if(filter && filter->target==Type::invalid)
                throw Error("E_ARGUMENT",values.location,"Property result type filter cannot be null","Тип результата в фильтре свойства не может быть nil");
            const bool indexed=method==M::get_property_indices || method==M::get_property_typed_indices;
            const auto indices=indexed ? lookup_indices(values,arguments[method==M::get_property_indices ? 2U : 3U],options)
                : std::vector<ReflectedType>{};
            IndexLookupWork lookup_work{values,options};
            std::optional<std::size_t> found;
            for(std::size_t index=0;index<members.size();++index){
                const auto& member=members[index];
                if(filter && *filter!=ReflectedType{metadata_type(member.type)})continue;
                if(from_utf8(member.display_name.empty() ? member.name : member.display_name)==string_text(arguments[1])){
                    if(indexed){
                        if(member.indices.size()!=indices.size())continue;
                        bool matches=true;
                        for(std::size_t position=0;position<indices.size();++position)
                            if(!lookup_index_compatible(lookup_work,indices[position],member.indices[position])){matches=false;break;}
                        if(!matches)continue;
                        if(found){
                            if(lookup_more_specific(lookup_work,member,members[*found],indices))found=index;
                            continue;
                        }
                    }
                    if(found && filter && member.owner!=members[*found].owner)continue;
                    if(found)throw Error("E_AMBIGUOUS",values.location,"More than one property matches the requested name",
                        "Указанному имени соответствует несколько свойств");
                    found=index;
                }
            }
            if(found)return property(values,owner,target,static_cast<std::int32_t>(*found));
            return values.zero(owner);
        }
        auto result=values.array(signature.result,0);
        for(std::size_t index=0;index<members.size();++index)
            result->items.push_back(values.cell(owner,property(values,owner,target,static_cast<std::int32_t>(index))));
        return result;
    }
    const auto& metadata=require_property(values,arguments[0]);
    const auto reflected=std::get<ReflectedType>(metadata.items[0]->value);
    const auto index=static_cast<std::size_t>(std::get<std::int32_t>(metadata.items[1]->value));
    if(!reflected_type_valid(values.program,reflected) || !compound(reflected.target))
        throw runtime_error(RuntimeError::invalid_bytecode,values.location);
    const auto members=properties(values,reflected.target);
    if(index>=members.size())throw runtime_error(RuntimeError::invalid_bytecode,values.location);
    const auto& member=members[index];
    const bool native_country=type_info(values.program,member.owner).name==country_class_name;
    const bool native_grouping=grouping_interface_type(type_info(values.program,member.owner));
    switch(method){
    case M::member_type:return EnumValue{signature.result,16};
    case M::property_attributes:return EnumValue{signature.result,0};
    case M::property_special:return false;
    case M::name:return from_utf8(member.display_name.empty() ? member.name : member.display_name);
    case M::property_type:return ReflectedType{short_string(member.type) ? Type::string : member.type};
    case M::declaring_type:return ReflectedType{member.owner};
    case M::reflected_type:return reflected;
    case M::can_read:return native_country || native_grouping || member.getter.has_value();
    case M::can_write:return member.setter.has_value();
    case M::get_index_parameters:{
        const auto parameter=type_info(values.program,signature.result).element;
        const auto empty_key=parameter_cache_key(values,reflected,static_cast<std::int32_t>(index),15);
        if(member.indices.empty())if(auto cached=values.reflected_properties[empty_key].lock())return cached;
        auto result=values.array(signature.result,0);
        for(std::size_t position=0;position<member.indices.size();++position)
            result->items.push_back(values.cell(parameter,parameter_info(values,parameter,reflected,
                static_cast<std::int32_t>(index),static_cast<std::int32_t>(position))));
        if(member.indices.empty())values.reflected_properties[empty_key]=result;
        return result;
    }
    case M::to_string:{
        auto result=property_signature_type(values,member.type,options)+u" "+from_utf8(member.display_name.empty() ? member.name : member.display_name);
        if(!member.indices.empty()){
            result+=u" [";
            for(std::size_t index=0;index<member.indices.size();++index){
                if(index)result+=u", ";
                result+=property_signature_type(values,member.indices[index],options);
            }
            result+=u"]";
        }
        return result;
    }
    case M::get_value:case M::get_value_indexed:{
        if(!native_country && !native_grouping && !member.getter)
            throw Error("E_ARGUMENT",values.location,"Property has no getter","У свойства нет метода чтения");
        if(member.static_member){
            const auto indices=index_arguments(values,member,method==M::get_value_indexed ? &arguments[2] : nullptr);
            return read_property(values,member,signature.result,indices);
        }
        const auto& input=property_target(values,member,arguments[1]);
        auto indices=index_arguments(values,member,method==M::get_value_indexed ? &arguments[2] : nullptr);
        if(native_country){
            const auto& instance=std::get<std::shared_ptr<Aggregate>>(input.value);
            const auto name=from_utf8(member.name);
            const auto field=std::ranges::find(property_names,name);
            if(field==property_names.end())throw runtime_error(RuntimeError::invalid_bytecode,values.location);
            return values.box_value(signature.result,member.type,instance->items[static_cast<std::size_t>(field-property_names.begin())]->value);
        }
        if(native_grouping){const auto value=interface_invoke(values,member.owner,0,input.value,{},options);return values.box_value(signature.result,member.type,value);}
        indices.insert(indices.begin(),input.value);
        const auto actual=std::get<std::shared_ptr<Aggregate>>(input.value)->type;
        return read_property(values,member,signature.result,indices,actual);
    }
    case M::set_value:case M::set_value_indexed:{
        if(!member.setter)throw Error("E_ARGUMENT",values.location,"Property has no setter","У свойства нет метода записи");
        const Cell* input=member.static_member ? nullptr : &property_target(values,member,arguments[1]);
        auto parameters=index_arguments(values,member,method==M::set_value_indexed ? &arguments[3] : nullptr);
        parameters.push_back(property_argument(values,member.type,arguments[2]));
        auto target=*member.setter;
        if(input){
            parameters.insert(parameters.begin(),input->value);
            const auto actual=std::get<std::shared_ptr<Aggregate>>(input->value)->type;
            target=virtual_method_target(values.program,target,actual,values.location);
        }
        if(!values.invoke)throw runtime_error(RuntimeError::invalid_bytecode,values.location);
        initialize_property_owner(values,member);
        (void)values.invoke(target,parameters);
        return std::int32_t{0};
    }
    case M::attributes:case M::attributes_typed:case M::is_defined:{
        Type filter=Type::invalid;
        if(method!=M::attributes){
            const auto requested=descriptor(values,arguments[1]);
            const auto base=named_type(types,system_attribute_name);
            if(requested.implementation || (requested.target!=base && !class_reference_compatible(types,requested.target,base)))
                throw Error("E_ARGUMENT",values.location,"Attribute filter must derive from System.Attribute",
                    "Тип фильтра должен наследовать System.Attribute");
            filter=requested.target;
        }
        const auto includes=[&](const auto& attribute){return filter==Type::invalid || attribute.type==filter
            || class_reference_compatible(types,attribute.type,filter);};
        if(method==M::is_defined)return std::ranges::any_of(member.attributes,includes);
        auto result=values.array(signature.result,0);
        for(const auto& attribute:member.attributes){
            if(!includes(attribute))continue;
            auto entry=values.zero(attribute.type,true);
            std::get<std::shared_ptr<Aggregate>>(entry)->items[0]->value=attribute.arguments[0];
            const auto object=type_info(values.program,signature.result).element;
            result->items.push_back(values.cell(object,values.box_value(object,attribute.type,std::move(entry))));
        }
        return result;
    }
    default:throw runtime_error(RuntimeError::invalid_bytecode,values.location);
    }
}
}
