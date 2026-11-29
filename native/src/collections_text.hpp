#pragma once
#include "abc/core.hpp"
namespace abc {
struct Values;
inline bool collection_text_kind(CompoundKind kind){
    return endpoint_collection(kind) || buffer_collection(kind)
        || kind==CompoundKind::association || kind==CompoundKind::linked_list;
}
std::u16string collections_text(Values&,const Value&,Type,const ExecutionOptions&);
}
