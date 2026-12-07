#include "value_hash.hpp"
#include "runtime_values.hpp"
#include "ordinal_range.hpp"
#include "real_interval.hpp"
#include "big_integer_runtime.hpp"
#include "calendar.hpp"
#include "guid.hpp"
#include "sql_guid.hpp"
#include "sql_binary.hpp"
#include "countries.hpp"
#include "optional_attribute.hpp"
#include "complex_number.hpp"
#include "decimal.hpp"
#include "interfaces.hpp"
#include "record_value.hpp"
#include "graph_planar.hpp"
#include "drawing_color.hpp"
#include "drawing_point.hpp"
#include <cmath>
#include <bit>
#include <type_traits>
namespace abc {
void ValueHashWork::step(){if(done>=options.instruction_limit)throw runtime_error(RuntimeError::instruction_limit,values.location);if((done++&255U)==0 && options.cancelled && options.cancelled())throw runtime_error(RuntimeError::cancelled,values.location);}
namespace {std::size_t mix(std::size_t seed,std::size_t value){return (seed^value)*static_cast<std::size_t>(1099511628211ULL);}}
#if defined(_MSC_VER)
__declspec(noinline)
#elif defined(__GNUC__)
__attribute__((noinline))
#endif
std::optional<Value> object_identity_override(Values& values,const Value& receiver,const Value* argument){
    const auto* stored=std::get_if<std::shared_ptr<Aggregate>>(&receiver);
    if(!stored || !*stored || (*stored)->nil)return {};
    auto object=*stored;
    std::shared_ptr<Cell> boxed_record;
    if(type_info(values.program,object->type).kind==CompoundKind::boxed_object){
        if(object->items.empty())return {};
        const auto payload=object->items[0];
        stored=std::get_if<std::shared_ptr<Aggregate>>(&payload->value);
        if(!stored || !*stored || (*stored)->nil)return {};
        object=*stored;
        if(type_info(values.program,object->type).kind==CompoundKind::record)boxed_record=payload;
    }
    const auto kind=type_info(values.program,object->type).kind;
    if(kind!=CompoundKind::object_class && kind!=CompoundKind::record)return {};
    for(auto owner=object->type;owner!=Type::invalid;owner=class_parent(values.program.types,owner)){
        for(std::size_t id=0;id<values.program.routines.size();++id){
            const auto& routine=values.program.routines[id];
            if(routine.owner!=owner || !(argument ? routine.object_equals_override : routine.object_hash_override))continue;
            std::vector<Value> args{boxed_record ? Value{boxed_record} : Value{object}};
            if(argument){
                const auto& other=std::get<std::shared_ptr<Aggregate>>(*argument);
                args.push_back(type_info(values.program,other->type).kind==CompoundKind::boxed_object ? *argument
                    : values.box_value(routine.parameters[1].type,other->type,values.copy(*argument)));
            }
            if(!values.invoke)throw runtime_error(RuntimeError::invalid_bytecode,values.location);
            return values.invoke(id,args);
        }
    }
    return {};
}
bool value_equal(ValueHashWork& work,const Value& a,const Value& b,bool dispatch_override){
    work.step();
    if(const auto* x=std::get_if<float>(&a)){const auto y=std::get<float>(b);return *x==y || (std::isnan(*x) && std::isnan(y));}
    if(const auto* x=std::get_if<double>(&a)){const auto y=std::get<double>(b);return *x==y || (std::isnan(*x) && std::isnan(y));}
    if(const auto* x=std::get_if<std::u16string>(&a)){const auto* y=std::get_if<std::u16string>(&b);if(!y || x->size()!=y->size())return false;for(std::size_t i=0;i<x->size();++i){work.step();if((*x)[i]!=(*y)[i])return false;}return true;}
    if(const auto* x=std::get_if<std::shared_ptr<Aggregate>>(&a)){
        const auto& left=record_box_value(*x);const auto& y=record_box_value(std::get<std::shared_ptr<Aggregate>>(b));const auto& shape=type_info(work.values.program,left->type);const auto kind=shape.kind;
        if(kind==CompoundKind::callable)return callable_equal(work.values.program,*left,*y);
        if(dispatch_override && !left->nil && !y->nil)if(const auto result=object_identity_override(work.values,a,&b))return std::get<bool>(*result);
        if(kind==CompoundKind::boxed_object && !left->nil && !y->nil && !left->items.empty() && !y->items.empty()){
            const auto& first=*left->items.front();const auto& second=*y->items.front();
            // EqualityComparer<Object> uses virtual value equality, separately
            // from Pascal's Object reference equality operator.
            if(first.type!=second.type)return false;
            if(!compound(first.type))return value_equal(work,first.value,second.value);
            const auto& payload=type_info(work.values.program,first.type);
            if(payload.kind==CompoundKind::record || payload.kind==CompoundKind::tuple || payload.kind==CompoundKind::enumeration || payload.kind==CompoundKind::callable
                || payload.name==country_attribute_name || payload.name==optional_attribute_name)
                return value_equal(work,first.value,second.value);
        }
        if(shape.name==country_attribute_name){
            if(left->nil || y->nil)return left->nil==y->nil;
            return left->type==y->type && left->items[0]->value==y->items[0]->value;
        }
        if(shape.name==optional_attribute_name){
            if(left->nil || y->nil)return left->nil==y->nil;
            return left->type==y->type;
        }
        if(kind==CompoundKind::record || kind==CompoundKind::tuple){if(left->nil || y->nil)return left->nil==y->nil;if(left->type!=y->type)return false;
            if(decimal_type(shape))return compare_decimal_values(Value{left},Value{y},work.values.location)==0;
            if(calendar_record(shape))return compare_calendar_values(Value{left},Value{y})==0;
            if(guid_record_type(shape))return compare_guid(Value{left},Value{y})==0;
            if(date_offset_record(shape))return compare_date_offsets(Value{left},Value{y})==0;
            if(sql_guid_record(shape))return compare_sql_guids(Value{left},Value{y})==0;
            if(sql_binary_record(shape))return compare_sql_binaries(Value{left},Value{y})==0;
            // RealRange overrides object equality using its IEEE comparison operator.
            if(real_interval_type(shape))return std::get<double>(left->items[0]->value)==std::get<double>(y->items[0]->value)&&std::get<double>(left->items[1]->value)==std::get<double>(y->items[1]->value);
            if(!graph_planar_record(shape) && bitwise_primitive_record(work.values.program.types,shape)){
                for(std::size_t i=0;i<left->items.size();++i){
                    work.step();const auto& first=left->items[i]->value;const auto& second=y->items[i]->value;
                    if(shape.fields[i].type==Type::single){
                        if(std::bit_cast<std::uint32_t>(std::get<float>(first))!=std::bit_cast<std::uint32_t>(std::get<float>(second)))return false;
                    }else if(shape.fields[i].type==Type::real){
                        if(std::bit_cast<std::uint64_t>(std::get<double>(first))!=std::bit_cast<std::uint64_t>(std::get<double>(second)))return false;
                    }else if(!value_equal(work,first,second))return false;
                }
                return true;
            }
            for(std::size_t i=0;i<left->items.size();++i){
                const auto& first=left->items[i]->value;const auto& second=y->items[i]->value;
                // ValueType.Equals invokes a nonnil field's virtual Equals even
                // when the other field is nil. Tuple/default comparer policy
                // instead short-circuits nil operands.
                if(kind==CompoundKind::record && shape.native_record==NativeRecord::none){
                    const auto* other=std::get_if<std::shared_ptr<Aggregate>>(&second);
                    if(other && (!*other || (*other)->nil)){
                        work.step();
                        if(const auto result=object_identity_override(work.values,first,&second)){
                            if(!std::get<bool>(*result))return false;
                            continue;
                        }
                    }
                }
                if(!value_equal(work,first,second))return false;
            }return true;}
    }
    return work.values.equal(a,b);
}
std::size_t value_hash(ValueHashWork& work,const Value& value){
    work.step();
    return std::visit([&](const auto& v)->std::size_t{
        using T=std::decay_t<decltype(v)>;
        if constexpr(std::is_same_v<T,std::u16string>){std::size_t result=1469598103934665603ULL;for(const auto c:v){work.step();result=mix(result,c);}return result;}
        else if constexpr(std::is_same_v<T,NewSetValue>)return value_hash(work,v.storage->value);
        else if constexpr(std::is_same_v<T,NilString>)return 0;
        else if constexpr(std::is_same_v<T,EnumValue>)return std::hash<std::int32_t>{}(v.value);
        else if constexpr(std::is_same_v<T,ReflectedType>)return mix(mix(static_cast<unsigned>(v.target),v.implementation),static_cast<unsigned>(v.source));
        else if constexpr(std::is_same_v<T,BigInteger>){big_work(v.bits()/16+1,work.values.location,work.options);std::size_t result=0;for(const auto c:v.text(16)){work.step();result=mix(result,static_cast<unsigned char>(c));}return result;}
        else if constexpr(std::is_same_v<T,std::shared_ptr<Aggregate>>){
            if(record_box_identity(v.get())!=v.get())return value_hash(work,Value{v->sequence->source});
            if(!v || v->nil)return 0;const auto& shape=type_info(work.values.program,v->type);const auto kind=shape.kind;
            if(const auto result=object_identity_override(work.values,value))return static_cast<std::uint32_t>(std::get<std::int32_t>(*result));
            if(kind==CompoundKind::boxed_object && !v->items.empty()){
                const auto& item=*v->items.front();
                if(!compound(item.type))return value_hash(work,item.value);
                const auto& payload=type_info(work.values.program,item.type);
                if(payload.kind==CompoundKind::record || payload.kind==CompoundKind::tuple || payload.kind==CompoundKind::enumeration || payload.kind==CompoundKind::callable
                    || payload.name==country_attribute_name || payload.name==optional_attribute_name)return value_hash(work,item.value);
                if(const auto* object=std::get_if<std::shared_ptr<Aggregate>>(&item.value))
                    return std::hash<const void*>{}(object->get());
            }
            if(ordinal_range_type(shape))return static_cast<std::uint32_t>(ordinal_range_hash(v));
            if(real_interval_type(shape))return static_cast<std::uint32_t>(real_interval_hash(v));
            if(decimal_type(shape))return static_cast<std::uint32_t>(decimal_hash_code(value));
            if(calendar_record(shape))return static_cast<std::uint32_t>(calendar_hash_code(value));
            if(guid_record_type(shape))return static_cast<std::uint32_t>(guid_hash_code(value));
            if(date_offset_record(shape))return static_cast<std::uint32_t>(date_offset_hash(value));
            if(sql_guid_record(shape))return static_cast<std::uint32_t>(sql_guid_hash(value));
            if(sql_binary_record(shape))return static_cast<std::uint32_t>(sql_binary_hash(value));
            if(shape.name==country_attribute_name)return static_cast<std::uint32_t>(std::get<std::int32_t>(v->items[0]->value));
            if(shape.name==optional_attribute_name)return static_cast<std::uint32_t>(value_hash(work,Value{ReflectedType{v->type}}));
            if(complex_number_type(shape))return static_cast<std::uint32_t>(complex_hash_code(value));
            if(graph_planar_record(shape))return graph_planar_hash(*v);
            if(drawing_color_type(shape))return drawing_color_hash(*v);
            if(drawing_point_type(shape))return drawing_point_hash(*v);
            if(kind==CompoundKind::record || kind==CompoundKind::tuple){std::size_t result=0;for(const auto& field:v->items)result=mix(result,value_hash(work,field->value));return result;}
            if(kind==CompoundKind::callable)return callable_hash(work.values.program,*v);
            if(kind==CompoundKind::sequence && v->sequence && (collection_sequence(v->sequence->provider) || v->sequence->provider==SequenceProvider::hash_set || dictionary_provider(v->sequence->provider)))return std::hash<const void*>{}(v->sequence->source.get());
            return std::hash<const void*>{}(v.get());
        }else if constexpr(std::is_same_v<T,std::shared_ptr<Cell>> || std::is_same_v<T,std::shared_ptr<TextFile>>)return std::hash<const void*>{}(v.get());
        else if constexpr(std::is_floating_point_v<T>)return std::isnan(v) ? 0x7ff80000U : std::hash<T>{}(v);
        else return std::hash<T>{}(v);
    },value);
}
}
