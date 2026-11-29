#include "type_references.hpp"
#include "diagnostics.hpp"
#include "runtime_values.hpp"
#include "type_names.hpp"

namespace abc {
bool contains_reference_types(const Program& program,ReflectedType descriptor,SourceLocation location,const ExecutionOptions& options){
    if(!reflected_type_valid(program,descriptor))throw runtime_error(RuntimeError::invalid_bytecode,location);
    if(descriptor.target==Type::invalid)throw runtime_error(RuntimeError::nil_reference,location);
    std::uint64_t work=0;
    const auto step=[&]{
        if(work>=options.instruction_limit)throw runtime_error(RuntimeError::instruction_limit,location);
        ++work;
        if(options.cancelled && options.cancelled())throw runtime_error(RuntimeError::cancelled,location);
    };
    step();
    // Runtime implementations represented by descriptor tags are source
    // classes, regardless of the native implementation's storage layout.
    if(descriptor.implementation)return true;
    struct Frame {Type type;std::size_t next=0;bool entered=false;};
    std::vector<Frame> pending{{descriptor.target}};
    std::vector<std::uint8_t> state(program.types.size());
    while(!pending.empty()){
        step();
        auto& frame=pending.back();const auto type=frame.type;
        if(!frame.entered){
            if(type==Type::big_integer || type==Type::string || type==Type::text_file
                || type==Type::type_descriptor || short_string(type))return true;
            if(scalar(type) || type==Type::unit){pending.pop_back();continue;}
            if(!valid_value_type(program,type))throw runtime_error(RuntimeError::invalid_bytecode,location);
            const auto& shape=type_info(program,type);
            if(shape.kind==CompoundKind::enumeration){pending.pop_back();continue;}
            if(shape.kind!=CompoundKind::record)return true;
            // These facts describe the original Framework structs, not C++
            // backing fields (Decimal uses BigInteger internally here).
            switch(shape.native_record){
            case NativeRecord::complex:case NativeRecord::date_time:case NativeRecord::time_span:
            case NativeRecord::decimal_value:case NativeRecord::guid:case NativeRecord::date_time_offset:
            case NativeRecord::sql_decimal:case NativeRecord::sql_money:case NativeRecord::sql_date_time:
                pending.pop_back();continue;
            case NativeRecord::dictionary_enumerator:case NativeRecord::collection_enumerator:
            case NativeRecord::sql_guid:case NativeRecord::sql_binary:return true;
            default:break;
            }
            const auto index=static_cast<unsigned>(type)-64U;
            if(state[index]==1)throw runtime_error(RuntimeError::invalid_bytecode,location);
            if(state[index]==2){pending.pop_back();continue;}
            state[index]=1;frame.entered=true;
        }
        const auto& fields=type_info(program,type).fields;
        if(frame.next==fields.size()){
            state[static_cast<unsigned>(type)-64U]=2;pending.pop_back();continue;
        }
        const auto child=fields[frame.next++].type;
        pending.push_back({child});
    }
    return false;
}
}
