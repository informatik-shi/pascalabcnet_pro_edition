#pragma once
#include "abc/core.hpp"
namespace abc {
struct Values;
inline constexpr std::string_view grouping_interface_name="$system.linq.igrouping";
inline constexpr std::string_view grouping_class_name="$system.linq.lookup.grouping";
inline bool grouping_interface_type(const TypeInfo& type){return type.kind==CompoundKind::user_interface && type.name==grouping_interface_name;}
inline Type grouping_key_type(const TypeInfo& type){const auto& members=type.interfaces.read().members;return members.empty() ? Type::invalid : members[0].result;}
inline Type grouping_element_type(const std::vector<TypeInfo>& types,const TypeInfo& type){
    const auto& parents=type.interfaces.read().parents;if(parents.size()!=1 || !compound(parents[0]))return Type::invalid;
    const auto index=static_cast<unsigned>(parents[0])-64U;if(index>=types.size() || types[index].kind!=CompoundKind::sequence)return Type::invalid;return types[index].element;
}
bool grouping_signature(const Program&,Type,std::size_t);
// Type IDs are bounded below 32768; bit 31 was outside every valid selector ID.
inline constexpr std::size_t grouping_comparer_flag=std::size_t{1}<<31U;
inline Type grouping_callback(std::size_t operand){return static_cast<Type>((operand>>16U)&32767U);}
bool grouped_values_signature(const Program&,Type,Type,Type owner=Type::invalid);
enum class GroupingMetadataKind { query,group,outer_cursor,inner_cursor };
struct GroupingMetadata {GroupingMetadataKind kind;Type key,element;};
std::optional<GroupingMetadata> grouping_metadata(const Program&,const ReflectedType&);
std::shared_ptr<Aggregate> grouping_sequence(Values&,Type,Type,const std::shared_ptr<Aggregate>&,const std::shared_ptr<Aggregate>&,const std::shared_ptr<Aggregate>&,const ExecutionOptions&);
std::shared_ptr<Aggregate> grouping_begin(Values&,const std::shared_ptr<Aggregate>&,const ExecutionOptions&);
}
