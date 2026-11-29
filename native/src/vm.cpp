#include "object_payload.hpp"
#include "nongeneric_comparable.hpp"
#include "abc/core.hpp"
#include "constant.hpp"
#include <sstream>
#include "number.hpp"
#include "diagnostics.hpp"
#include "stdlib.hpp"
#include "sockets.hpp"
#include "runtime_values.hpp"
#include "utils_eval.hpp"
#include "utils_marshal.hpp"
#include "guid.hpp"
#include "sql_scalar.hpp"
#include "sql_decimal.hpp"
#include "sql_money.hpp"
#include "sql_date_time.hpp"
#include "sql_guid.hpp"
#include "sql_binary.hpp"
#include "countries.hpp"
#include "reflection.hpp"
#include "calendar.hpp"
#include "record_initialization.hpp"
#include "files.hpp"
#include "linked.hpp"
#include "text_file.hpp"
#include "integer_values.hpp"
#include "random.hpp"
#include "console_input.hpp"
#include "console_output.hpp"
#include "formatting.hpp"
#include "composite_format.hpp"
#include "number_format.hpp"
#include "string_arrays.hpp"
#include "school.hpp"
#include "school_ip.hpp"
#include "sequences.hpp"
#include "sequence_scope.hpp"
#include "generators.hpp"
#include "random_sequence.hpp"
#include "directory_sequence.hpp"
#include "array_views.hpp"
#include "matrix_operations.hpp"
#include "array_operations.hpp"
#include "collection_operations.hpp"
#include "matrix_construction.hpp"
#include "list_operations.hpp"
#include "timing.hpp"
#include "environment.hpp"
#include "termination.hpp"
#include "encoding.hpp"
#include "native_resource.hpp"
#include "type_names.hpp"
#include "single.hpp"
#include "enumeration.hpp"
#include "comparable.hpp"
#include "comparison.hpp"
#include "equality.hpp"
#include "sorting.hpp"
#include "ini_file.hpp"
#include "compound.hpp"
#include "hash_set.hpp"
#include "sorted_set.hpp"
#include "dictionary.hpp"
#include "enumerator.hpp"
#include "sequence_set.hpp"
#include "interfaces.hpp"
#include "collection_interface.hpp"
#include "ordinal_range.hpp"
#include "real_interval.hpp"
#include "new_set.hpp"
#include "print.hpp"
#include "file_encoding.hpp"
#include "file_lines.hpp"
#include "big_integer_runtime.hpp"

#include <charconv>
#include <algorithm>
#include <cmath>
#include <limits>
#include <type_traits>
#include <array>
#include <bit>
#include <chrono>
#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
#endif

namespace abc {
namespace {

// Read real frames rather than local addresses, which ASan may place on a fake stack.
#if defined(_MSC_VER) && !defined(__clang__)
__declspec(noinline) std::uintptr_t native_stack_address(){return reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress());}
#else
__attribute__((noinline)) std::uintptr_t native_stack_address(){return reinterpret_cast<std::uintptr_t>(__builtin_frame_address(0));}
#endif
constexpr std::size_t native_callback_stack_limit=256*1024,native_cleanup_stack_limit=384*1024;

[[noreturn]] void trap(const Instruction& instruction, RuntimeError id, std::string_view context = {}) {
    throw runtime_error(id, instruction.location, context);
}

template<class T> T integer_operation(T a, T b, const Instruction& instruction) {
    constexpr auto min = std::numeric_limits<T>::min();
    constexpr auto max = std::numeric_limits<T>::max();
    const auto overflow = [&]() -> T { trap(instruction, RuntimeError::integer_overflow); };
    switch (instruction.op) {
    case Op::add:
        if ((b > 0 && a > max - b) || (b < 0 && a < min - b)) return overflow();
        return static_cast<T>(a + b);
    case Op::subtract:
        if ((b > 0 && a < min + b) || (b < 0 && a > max + b)) return overflow();
        return static_cast<T>(a - b);
    case Op::multiply: {
        using U = std::make_unsigned_t<T>;
        const auto magnitude = [](T value) -> U {
            return value < 0 ? static_cast<U>(-(value + 1)) + U{1} : static_cast<U>(value);
        };
        const bool negative = (a < 0) != (b < 0);
        const U limit = negative ? magnitude(min) : static_cast<U>(max);
        const U left = magnitude(a), right = magnitude(b);
        if (right != 0 && left > limit / right) return overflow();
        const U product = left * right;
        if (negative && product == magnitude(min)) return min;
        return negative ? static_cast<T>(-static_cast<T>(product)) : static_cast<T>(product);
    }
    case Op::divide_int: case Op::modulo:
        if (b == 0) trap(instruction, RuntimeError::division_zero);
        if (a == min && b == -1) return instruction.op == Op::modulo ? T{0} : overflow();
        return instruction.op == Op::modulo ? static_cast<T>(a % b) : static_cast<T>(a / b);
    default: trap(instruction, RuntimeError::invalid_bytecode);
    }
}

std::uint64_t unsigned_operation(std::uint64_t a, std::uint64_t b, const Instruction& instruction) {
    switch (instruction.op) {
    case Op::add:
        if (a>UINT64_MAX-b) trap(instruction,RuntimeError::integer_overflow);
        return a+b;
    case Op::subtract:
        if (a<b) trap(instruction,RuntimeError::integer_overflow);
        return a-b;
    case Op::multiply:
        if (b && a>UINT64_MAX/b) trap(instruction,RuntimeError::integer_overflow);
        return a*b;
    case Op::divide_int: case Op::modulo:
        if (!b) trap(instruction,RuntimeError::division_zero);
        return instruction.op==Op::modulo ? a%b : a/b;
    default: trap(instruction,RuntimeError::invalid_bytecode);
    }
}

std::size_t random_signature(RandomArrayMethod method) {
    static const auto identifiers=[] {
        std::array<std::size_t,4> result{}; const auto catalog=stdlib::signatures();
        for (std::size_t i=0;i<result.size();++i) {
            const auto mode=static_cast<RandomArrayMethod>(i);
            const auto name=mode==RandomArrayMethod::rounded_real ? "randomreal" : "random";
            const auto parameters=mode==RandomArrayMethod::scaled_real ? std::vector<Type>{} : random_array_parameters(mode);
            const auto found=std::find_if(catalog.begin(),catalog.end(),[&](const auto& signature) {
                return signature.unit.empty() && signature.name==name && signature.parameters==parameters;
            });
            if (found==catalog.end()) throw runtime_error(RuntimeError::invalid_bytecode,{});
            result[i]=static_cast<std::size_t>(found-catalog.begin());
        }
        return result;
    }();
    return identifiers[static_cast<std::size_t>(method)];
}

std::string format(const Value& value, const Instruction& instruction) {
    if (const auto* big=std::get_if<BigInteger>(&value)) return checked_big(instruction.location,[&]{return big->text();});
    if (std::holds_alternative<NilString>(value)) return "nil";
    if (const auto* text = std::get_if<std::u16string>(&value)) return to_utf8(*text, true);
    if (const auto* ch=std::get_if<char16_t>(&value)) return to_utf8(std::u16string(1,*ch),true);
    if (const auto* boolean = std::get_if<bool>(&value)) return *boolean ? "True" : "False";
    char buffer[128];
    std::to_chars_result result;
    if (const auto* integer = std::get_if<std::int32_t>(&value)) result = std::to_chars(buffer, buffer + sizeof buffer, *integer);
    else if (const auto* wide = std::get_if<std::int64_t>(&value)) result = std::to_chars(buffer, buffer + sizeof buffer, *wide);
    else if (const auto* word = std::get_if<std::uint16_t>(&value)) result = std::to_chars(buffer, buffer + sizeof buffer, *word);
    else if (const auto* byte_value = std::get_if<std::uint8_t>(&value)) result = std::to_chars(buffer, buffer + sizeof buffer, *byte_value);
    else if (const auto* short_value = std::get_if<std::int8_t>(&value)) result = std::to_chars(buffer, buffer + sizeof buffer, *short_value);
    else if (const auto* small_value = std::get_if<std::int16_t>(&value)) result = std::to_chars(buffer, buffer + sizeof buffer, *small_value);
    else if (const auto* unsigned32 = std::get_if<std::uint32_t>(&value)) result = std::to_chars(buffer, buffer + sizeof buffer, *unsigned32);
    else if (const auto* unsigned64 = std::get_if<std::uint64_t>(&value)) result = std::to_chars(buffer, buffer + sizeof buffer, *unsigned64);
    else if(std::holds_alternative<float>(value)){const std::array<Value,1> args{value};return to_utf8(std::get<std::u16string>(*stdlib::invoke_text(stdlib::Function::float_to_str,args,instruction.location)));}
    else result = std::to_chars(buffer, buffer + sizeof buffer, std::get<double>(value));
    if (result.ec != std::errc{}) trap(instruction, RuntimeError::number_format);
    return {buffer, result.ptr};
}
std::u16string scalar_text(const Value& value, const Instruction& instruction) {
    if (std::holds_alternative<NilString>(value)) return u"nil";
    if (const auto* ch=std::get_if<char16_t>(&value)) return std::u16string(1,*ch);
    return value_type(value)==Type::string ? string_text(value) : from_utf8(format(value,instruction));
}
constexpr std::u16string_view file_newline=
#ifdef _WIN32
    u"\r\n";
#else
    u"\n";
#endif

void append_collection_text(Values& values,std::u16string& text, const Value& value, const Instruction& instruction,
    const ExecutionOptions& options,bool concatenate=false,const std::shared_ptr<Cell>& record_cell={}) {
    const auto& program=values.program;
    if (!concatenate && std::holds_alternative<NilString>(value)) trap(instruction,RuntimeError::nil_reference);
    const auto type=value_type(value);
    std::u16string part;
    if(compound(type) && (type_info(program,type).kind==CompoundKind::boxed_object
        || type_info(program,type).kind==CompoundKind::user_interface
        || type_info(program,type).kind==CompoundKind::array || native_object_reference_payload(program.types,type)
        || type_info(program,type).kind==CompoundKind::record)){
        const auto& object=std::get<std::shared_ptr<Aggregate>>(value);
        if(!object || object->nil){
            if(!concatenate)trap(instruction,RuntimeError::nil_reference);
        }else part=type_info(program,type).kind==CompoundKind::boxed_object
            ? std::u16string(string_text(object_method_to_string(values,value,options)))
            : record_cell && record_cell->type==type && type_info(program,type).kind==CompoundKind::record
                && type_info(program,type).native_record==NativeRecord::none ? std::u16string(string_text(record_cell_to_string(values,record_cell,options)))
            : framework_object_text(values,value,type,options);
    }else if(compound(type) && type_info(program,type).kind==CompoundKind::object_class){
        const auto& object=std::get<std::shared_ptr<Aggregate>>(value);
        if(!object || object->nil){
            if(!concatenate)trap(instruction,RuntimeError::nil_reference);
        }else part=string_text(class_object_to_string(values,value,options));
    }else if(type==Type::type_descriptor){
        if(std::get<ReflectedType>(value).target==Type::invalid){if(!concatenate)trap(instruction,RuntimeError::nil_reference);}
        else part=framework_object_text(values,value,type,options);
    }else part=enumeration(program,type) ? enum_text(program,std::get<EnumValue>(value),instruction.location)
        : type==Type::string ? string_text(value)
        : type==Type::character ? std::u16string(1,std::get<char16_t>(value)) : from_utf8(format(value,instruction));
    if (part.size() >= 1'048'576 || text.size() > 1'048'576 - part.size() - 1) trap(instruction,RuntimeError::string_limit);
    text += part; text += u' ';
}

} // namespace

namespace {
Value typed_value_copy(Values& values,Type type,const Value& value){
    if(compound(type)&&type_info(values.program,type).kind==CompoundKind::record){
        const auto* object=std::get_if<std::shared_ptr<Aggregate>>(&value);
        if(object&&*object&&(*object)->boxed)return record_interface_copy(values,*object,false);
    }
    return values.copy(value);
}
const Value& method_receiver_value(const Value& value){
    if(const auto* cell=std::get_if<std::shared_ptr<Cell>>(&value))return (*cell)->value;
    return value;
}
Value method_receiver_reference(Values& values,Type owner,const Value& value){
    if(const auto* cell=std::get_if<std::shared_ptr<Cell>>(&value)){if(!*cell||(*cell)->type!=owner)throw runtime_error(RuntimeError::invalid_bytecode,values.location);return value;}
    const auto* object=std::get_if<std::shared_ptr<Aggregate>>(&value);if(!object||!*object||(*object)->type!=owner)throw runtime_error(RuntimeError::invalid_bytecode,values.location);
    return values.cell(owner,value);
}
Value callback_argument(Values& values,const Routine& routine,std::size_t index,const Value& value){
    if(index==0&&routine.owner!=Type::invalid&&type_info(values.program,routine.owner).kind==CompoundKind::record&&std::holds_alternative<std::shared_ptr<Aggregate>>(value))return values.cell(routine.owner,values.copy(value));
    return values.copy(value);
}
}
static std::int32_t execute_impl(const Program& program, std::istream& input, std::ostream& output, const ExecutionOptions& requested_options, Value* constant_result) {
    auto options=requested_options;
    auto cleanup_deadline=std::chrono::steady_clock::time_point::max();bool cleanup_started=false;
    auto cleanup_options=requested_options;cleanup_options.cancelled=[&]{return std::chrono::steady_clock::now()>=cleanup_deadline;};cleanup_options.instruction_limit=requested_options.cleanup_instruction_limit;cleanup_options.allocation_limit=requested_options.cleanup_allocation_limit;
    const auto stack_origin=native_stack_address();
    try { verify(program); }
    catch (const Error& error) {
        throw Error(error.code, error.location, error.what(), "Некорректный байт-код: выполнение невозможно");
    }
    Values values{program,options.allocation_limit};
    struct ClosureTracker {
        struct Entry { std::weak_ptr<Aggregate> object; std::shared_ptr<Aggregate> retained; };
        std::vector<Entry> entries;
        ~ClosureTracker() {
            // Hold surviving closures before breaking edges, without allocating in cleanup.
            for (auto& entry:entries) entry.retained=entry.object.lock();
            for (auto& entry:entries) if (entry.retained) entry.retained->captures.clear();
        }
    } closures;
    ReferenceObjects objects;values.observe_object=[&](const auto& object){objects.observe(object);};
    LinkedRuntime linked{values,{}};
    FileContext files;files.execution_options=&options;
    EncodingContext encodings;
    RandomContext random;
    SchoolContext school;
    TimeContext timing;
    ProgramEnvironment environment(options);
    SocketContext sockets;
    ConsoleInput console(input,options);
    std::vector<std::shared_ptr<Cell>> globals(program.locals.size());
    for (std::size_t i = 0; i < program.locals.size(); ++i) if (program.locals[i].global)
        globals[i] = values.cell(program.locals[i].type,values.zero(program.locals[i].type,false,static_field_storage(program,i)));
    struct Frame {
        const std::vector<Instruction>* code;
        const Routine* routine;
        std::vector<std::shared_ptr<Cell>> locals;
        std::size_t pc = 0, base = 0;
        std::vector<std::shared_ptr<Aggregate>> cursors{};
        Type base_constructor_start=Type::invalid;
        std::optional<SourceLocation> native_call_location{};
    };
    std::deque<Frame> frames{{&program.code,nullptr,globals,0,0}};
    std::vector<Value> stack;
    std::uint64_t steps = 0,cleanup_steps=0;
    // Keep a bounded reserve for user finally code after the normal budget expires.
    std::size_t cleanup_cells=requested_options.cleanup_allocation_limit,cleanup_storage=requested_options.cleanup_allocation_limit;
    values.cleanup_mode=[&](bool enter){if(enter && !cleanup_started){cleanup_started=true;cleanup_deadline=std::chrono::steady_clock::now()+std::chrono::seconds{1};}std::swap(options,cleanup_options);std::swap(values.remaining,cleanup_cells);std::swap(values.list_storage_remaining,cleanup_storage);};
    ConsoleOutput console_output(output,options);
    auto write = [&](std::u16string_view text, const Instruction& instruction) {
        console_output.write(text,instruction.location);
    };
    const auto output_scalar=[&](const Value& value,const Instruction& instruction) {
        if (values.pabc_number_format && (std::holds_alternative<float>(value) || std::holds_alternative<double>(value)))
            return localize_number(format_scalar(value,instruction.location),pabc_number_settings(values),instruction.location);
        return scalar_text(value,instruction);
    };
    const auto output_object=[&](const Value& value,Type type,const Instruction& instruction) {
        return object_text(values,value,type,instruction.location,options,&pabc_number_settings(values));
    };
    auto pop = [&]() { auto value = std::move(stack.back()); stack.pop_back(); return value; };
    auto account_number=[&](const Value& result,std::span<const Value> inputs={}) {
        const auto* big=std::get_if<BigInteger>(&result);
        if (!big) return;
        for (const auto& input:inputs) if (const auto* source=std::get_if<BigInteger>(&input); source && big->shares_storage(*source)) return;
        values.number(result);
    };
    const TextEncoding initial_encoding{TextEncodingKind::windows1251,false,false};
    files.default_encoding=[&](SourceLocation location)->const TextEncoding* {
        return program.default_encoding ? &encoding_value(globals[*program.default_encoding]->value,location) : &initial_encoding;
    };
    const Value default_delimiter=std::u16string{u" "};
    auto delimiter_value=[&]()->const Value& { return program.print_delimiter ? globals[*program.print_delimiter]->value : default_delimiter; };
    stdlib::Context services{files,random,console,[&](std::u16string_view text,SourceLocation location) {
        Instruction instruction; instruction.location=location;
        write(text,instruction);
    },delimiter_value,options,school,values,timing,environment,sockets,[&]()->std::pair<const Value&,std::int32_t>{
        const auto& [host,port]=*program.client_server;
        return {globals[host]->value,std::get<std::int32_t>(globals[port]->value)};
    }};
    values.invoke_builtin=[&](std::size_t id,std::span<const Value> arguments){return stdlib::invoke(id,arguments,values.location,services);};
    const auto enter_routine=[&](std::size_t id,SourceLocation location,std::span<const std::shared_ptr<Cell>> captured={},Type base_constructor_start=Type::invalid) {
        if (id>=program.routines.size()) throw runtime_error(RuntimeError::invalid_bytecode,location);
        if (frames.size()>options.call_limit) throw runtime_error(RuntimeError::call_limit,location);
        const auto& routine=program.routines[id];
        if(routine.abstract_method)
            throw Error("E_ABSTRACT",location,"Abstract method has no implementation","У абстрактного метода нет реализации");
        if (captured.size()!=routine.captures.size()) throw runtime_error(RuntimeError::invalid_bytecode,location);
        if (routine.owner!=Type::invalid) {
            if(type_info(program,routine.owner).kind==CompoundKind::record)stack[stack.size()-routine.parameters.size()]=method_receiver_reference(values,routine.owner,stack[stack.size()-routine.parameters.size()]);
            const auto self=std::get<std::shared_ptr<Aggregate>>(method_receiver_value(stack[stack.size()-routine.parameters.size()]));
            if (!self || self->nil) throw runtime_error(RuntimeError::nil_reference,location);
        }
        Frame next{&routine.code,&routine,std::vector<std::shared_ptr<Cell>>(program.locals.size()),0,stack.size()-routine.parameters.size()};
        next.base_constructor_start=base_constructor_start;
        // Compiler-created standard routines have no Pascal body to report. Nested
        // standard calls inherit the external call site; user callbacks retain theirs.
        if(routine.name.starts_with("$stdlib."))
            next.native_call_location=frames.back().native_call_location.value_or(location);
        for (auto index:routine.locals) next.locals[index]=values.cell(program.locals[index].type,values.zero(program.locals[index].type));
        for (std::size_t i=routine.parameters.size();i>0;--i) {
            const auto& parameter=routine.parameters[i-1]; auto value=pop();
            if (parameter.by_reference) next.locals[parameter.local]=std::get<std::shared_ptr<Cell>>(value);
            else values.write(next.locals[parameter.local],value);
        }
        for (std::size_t n=0;n<captured.size();++n) {
            const auto index=routine.captures[n];
            if (!captured[n] || captured[n]->type!=program.locals[index].type) throw runtime_error(RuntimeError::invalid_bytecode,location);
            next.locals[index]=captured[n];
        }
        frames.push_back(std::move(next));
    };
    std::function<void(std::size_t)> run_to;
    const auto invoke_result=[&](std::size_t id,std::span<const Value> arguments,std::span<const std::shared_ptr<Cell>> captured)->Value {
        const auto location=values.location;
        const auto address=native_stack_address(),used=address>stack_origin ? address-stack_origin : stack_origin-address;
        if(used>(values.cleanup_depth ? native_cleanup_stack_limit : native_callback_stack_limit))throw Error("E_LIMIT",location,"Call stack limit exceeded","Превышен предел стека вызовов");
        struct RestoreLocation { Values& values; SourceLocation saved; ~RestoreLocation(){values.location=saved;} } restore{values,location};
        if (id>=program.routines.size() || program.routines[id].parameters.size()!=arguments.size())
            throw runtime_error(RuntimeError::invalid_bytecode,location);
        const auto procedure=program.routines[id].result==Type::unit;
        const auto depth=frames.size(),base=stack.size();
        for(std::size_t n=0;n<arguments.size();++n)stack.push_back(callback_argument(values,program.routines[id],n,arguments[n]));
        try{enter_routine(id,location,captured);run_to(depth);}catch(...){if(stack.size()>base)stack.resize(base);throw;}
        if (frames.size()!=depth || stack.size()!=base+(procedure ? 0U : 1U)) throw runtime_error(RuntimeError::invalid_bytecode,location);
        // Procedure callbacks return no operand; callers use only their side effects.
        return procedure ? Value{std::int32_t{0}} : pop();
    };
    values.invoke=[&](std::size_t id,std::span<const Value> arguments)->Value { return invoke_result(id,arguments,{}); };
    values.invoke_closure=[&](const std::shared_ptr<Aggregate>& callable,std::span<const Value> arguments)->Value {
        return invoke_result(values.callable_target(callable),arguments,callable->captures);
    };
    run_to=[&](std::size_t depth) {
    try{
    while (frames.size()>depth) {
        auto& frame = frames.back(); auto& locals = frame.locals;
        const auto& original_instruction=(*frame.code)[frame.pc++];
        std::optional<Instruction> relocated;
        if(frame.native_call_location){relocated=original_instruction;relocated->location=*frame.native_call_location;}
        const auto& instruction=relocated ? *relocated : original_instruction;values.location=instruction.location;
        if ((values.cleanup_depth ? cleanup_steps++ : steps++) >= options.instruction_limit) trap(instruction, RuntimeError::instruction_limit);
        if (options.cancelled && options.cancelled()) trap(instruction, RuntimeError::cancelled);
        switch (instruction.op) {
        case Op::sequence_snapshot: {
            const auto array=std::get<std::shared_ptr<Aggregate>>(pop());
            stack.emplace_back(sequence_snapshot(values,static_cast<Type>(instruction.operand),array,options)); break;
        }
        case Op::sequence_repeat: {
            const auto value=pop(); const auto count=std::get<std::int32_t>(pop());
            stack.emplace_back(sequence_repeat(values,instruction.type,count,value)); break;
        }
        case Op::sequence_range: {
            if (type_info(program,instruction.type).element==Type::real) {
                const auto step=std::get<double>(pop()),last=std::get<double>(pop()),first=std::get<double>(pop());
                stack.emplace_back(sequence_range_real(values,instruction.type,first,last,step));
            } else if (type_info(program,instruction.type).element==Type::big_integer) {
                const auto step=instruction.operand ? std::get<BigInteger>(pop()) : checked_big(instruction.location,[]{return BigInteger::from_signed(1);});
                if (!instruction.operand) values.number(step);
                const auto last=std::get<BigInteger>(pop()),first=std::get<BigInteger>(pop());
                stack.emplace_back(sequence_range_big(values,instruction.type,first,last,step));
            } else {
                const auto step=instruction.operand ? std::get<std::int32_t>(pop()) : 1;
                const auto last=pop(),first=pop();
                stack.emplace_back(instruction.operand ? sequence_range_step(values,instruction.type,first,last,step) : sequence_range(values,instruction.type,first,last));
            }
            break;
        }
        case Op::random_sequence: {
            const auto method=static_cast<RandomSequenceMethod>(instruction.operand);std::vector<Value> arguments(random_sequence_parameters(method).size());for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();
            stack.emplace_back(random_sequence_create(values,instruction.type,method,arguments));break;
        }
        case Op::sequence_join: {
            const auto delimiter=pop();const auto source=std::get<std::shared_ptr<Aggregate>>(pop());
            stack.emplace_back(sequence_join(values,source,delimiter,options));break;
        }
        case Op::list_copy: {
            const auto method=static_cast<ListCopy>(instruction.operand&3U);
            const auto count=list_copy_parameters(static_cast<Type>(instruction.operand>>2),method).size();std::vector<Value> arguments(count);
            for (auto i=count;i>0;--i) arguments[i-1]=pop();const auto source=std::get<std::shared_ptr<Aggregate>>(pop());
            list_copy(values,source,method,arguments,options);break;
        }
        case Op::list_capacity: {
            const auto method=static_cast<ListCapacity>(instruction.operand);
            const auto capacity=list_capacity_argument(method) ? std::get<std::int32_t>(pop()) : 0;
            const auto list=method==ListCapacity::construct ? std::shared_ptr<Aggregate>{} : std::get<std::shared_ptr<Aggregate>>(pop());
            auto result=list_capacity(values,instruction.type,list,method,capacity,options);
            if (list_capacity_result(instruction.type,method)!=Type::unit) stack.push_back(std::move(result));break;
        }
        case Op::list_bulk: {
            const auto input=std::get<std::shared_ptr<Aggregate>>(pop());const bool insert=bool(instruction.operand&1U);
            const auto index=insert ? std::get<std::int32_t>(pop()) : 0;const auto target=std::get<std::shared_ptr<Aggregate>>(pop());
            list_bulk(values,target,input,insert,index,options);break;
        }
        case Op::list_operation: {
            const auto method=static_cast<ListOperation>(instruction.operand&15U);
            const auto count=list_operation_parameters(type_info(program,instruction.type).element,method).size();std::vector<Value> arguments(count);
            for (auto i=count;i>0;--i) arguments[i-1]=pop();const auto source=std::get<std::shared_ptr<Aggregate>>(pop());
            auto result=list_operation(values,source,method,arguments,options);if (static_cast<Type>(instruction.operand>>4)!=Type::unit)stack.push_back(std::move(result));break;
        }
        case Op::matrix_build: {
            const auto method=static_cast<MatrixBuild>(instruction.operand&15U);
            const auto count=matrix_build_parameters(static_cast<Type>(instruction.operand>>4),method).size();std::vector<Value> arguments(count);
            for (auto i=count;i>0;--i) arguments[i-1]=pop();
            stack.push_back(matrix_build(values,instruction.type,method,arguments,options));break;
        }
        case Op::collection_operation: {
            const auto argument=pop(); const auto source=std::get<std::shared_ptr<Aggregate>>(pop());
            const auto output=static_cast<Type>(instruction.operand>>16);
            auto result=collection_operation(values,output,source,static_cast<CollectionOperation>(instruction.operand&7U),argument,options);
            if (output!=Type::unit) stack.push_back(std::move(result)); break;
        }
        case Op::array_operation: {
            const auto method=static_cast<ArrayOperation>(instruction.operand&255U);
            const auto count=array_operation_parameters(program,instruction.type,method).size(); std::vector<Value> arguments(count);
            for (auto i=count;i>0;--i) arguments[i-1]=pop();
            stack.push_back(array_operation(values,instruction.type,static_cast<Type>(instruction.operand>>8),method,arguments,options)); break;
        }
        case Op::matrix_operation: {
            const auto output=static_cast<Type>(instruction.operand>>16),array=static_cast<Type>((instruction.operand&65535U)>>4);
            const auto method=static_cast<MatrixMethod>(instruction.operand&15U);
            const auto count=matrix_parameters(array,method).size(); std::vector<Value> arguments(count);
            for (auto i=count;i>0;--i) arguments[i-1]=pop();
            const auto source=std::get<std::shared_ptr<Aggregate>>(pop());
            auto result=matrix_operation(values,output,array,source,method,arguments,options);
            if (output!=Type::unit) stack.push_back(std::move(result)); break;
        }
        case Op::array_view: {
            const auto callback=(instruction.operand&65535U)>>3;
            const auto callable=callback ? std::get<std::shared_ptr<Aggregate>>(pop()) : std::shared_ptr<Aggregate>{};
            const auto source=std::get<std::shared_ptr<Aggregate>>(pop());
            stack.emplace_back(array_view(values,static_cast<Type>(instruction.operand>>16),source,static_cast<ArrayViewMethod>(instruction.operand&7U),options,callable)); break;
        }
        case Op::next_permutation: {
            const auto array=std::get<std::shared_ptr<Aggregate>>(pop());
            stack.emplace_back(next_permutation(values,array,options)); break;
        }
        case Op::combinations: case Op::permutations: case Op::partial_permutations: {
            const auto count=std::get<std::int32_t>(pop()); auto source=pop();
            const auto method=instruction.op==Op::combinations ? CombinatorMethod::combinations
                : instruction.op==Op::permutations ? CombinatorMethod::permutations : CombinatorMethod::partial_permutations;
            stack.emplace_back(sequence_combinatorics(values,static_cast<Type>(instruction.operand>>16),static_cast<Type>(instruction.operand&65535U),instruction.type,std::move(source),count,method,options)); break;
        }
        case Op::cartesian_power: {
            const auto count=std::get<std::int32_t>(pop()); auto source=pop();
            stack.emplace_back(sequence_cartesian_power(values,static_cast<Type>(instruction.operand>>16),static_cast<Type>(instruction.operand&65535U),instruction.type,std::move(source),count,options)); break;
        }
        case Op::generator: {
            const auto method=static_cast<GeneratorMethod>(instruction.operand&255U);
            const auto callback=static_cast<Type>(instruction.operand>>8);
            const auto predicate=generator_while(method) ? std::get<std::shared_ptr<Aggregate>>(pop()) : std::shared_ptr<Aggregate>{};
            const auto count=generator_parameters(type_info(program,instruction.type).element,callback,method).size();
            // Own arguments across reentrant callbacks: the VM stack and frame vectors can move.
            std::vector<Value> arguments(count);
            for (auto n=count;n>0;--n) arguments[n-1]=pop();
            stack.push_back(generate_values(values,instruction.type,method,arguments,options,predicate)); break;
        }
        case Op::sequence_partition: {
            auto intervals=std::get<std::int32_t>(pop());
            if (instruction.operand) {
                if (intervals==INT32_MIN) trap(instruction,RuntimeError::integer_overflow);
                --intervals;
            }
            const auto last=std::get<double>(pop()),first=std::get<double>(pop());
            stack.emplace_back(sequence_partition(values,instruction.type,first,last,intervals)); break;
        }
        case Op::sequence_resume: {
            const auto index=std::get<std::int64_t>(pop()); const auto sequence=std::get<std::shared_ptr<Aggregate>>(pop());
            if (index<0) trap(instruction,RuntimeError::invalid_bytecode);
            stack.emplace_back(sequence_resume(values,sequence,static_cast<std::uint64_t>(index),options)); break;
        }
        case Op::sequence_wrap: {
            if(compound(instruction.type) && type_info(program,instruction.type).kind==CompoundKind::new_set){stack.emplace_back(new_set_sequence(values,static_cast<Type>(instruction.operand),std::get<NewSetValue>(pop())));break;}
            if (instruction.type==Type::string) { stack.emplace_back(sequence_text(values,static_cast<Type>(instruction.operand),pop())); break; }
            const auto source=std::get<std::shared_ptr<Aggregate>>(pop());
            if(ordinal_range_type(type_info(program,instruction.type))){stack.emplace_back(sequence_create(values,static_cast<Type>(instruction.operand),std::get<std::shared_ptr<Aggregate>>(values.copy(source)),SequenceProvider::ordinal_range));break;}
            if(type_info(program,instruction.type).kind==CompoundKind::sorted_set){
                stack.emplace_back(sequence_create(values,static_cast<Type>(instruction.operand),source,SequenceProvider::sorted_set));
                break;
            }
            if(ordered_dictionary_kind(type_info(program,instruction.type).kind)){
                stack.emplace_back(sequence_create(values,static_cast<Type>(instruction.operand),source,SequenceProvider::sorted_dictionary));
                break;
            }
            stack.emplace_back(sequence_create(values,static_cast<Type>(instruction.operand),source,type_info(program,instruction.type).kind==CompoundKind::dictionary ? SequenceProvider::dictionary_entries : type_info(program,instruction.type).kind==CompoundKind::dictionary_keys ? SequenceProvider::dictionary_keys : type_info(program,instruction.type).kind==CompoundKind::dictionary_values ? SequenceProvider::dictionary_values : type_info(program,instruction.type).kind==CompoundKind::array ? SequenceProvider::array : type_info(program,instruction.type).kind==CompoundKind::hash_set ? SequenceProvider::hash_set : SequenceProvider::list)); break;
        }
        case Op::sequence_dispose: {
            const auto cursor=std::get<std::shared_ptr<Aggregate>>(pop());
            auto& active=frame.cursors;const auto found=std::find(active.rbegin(),active.rend(),cursor);if(found!=active.rend())active.erase(std::next(found).base());
            sequence_dispose(values,cursor,options);break;
        }
        case Op::sequence_begin: {
            const auto cursor=sequence_begin(values,std::get<std::shared_ptr<Aggregate>>(pop()),options);
            try{frame.cursors.push_back(cursor);}catch(...){sequence_finish(values,cursor,options,std::current_exception());}
            stack.emplace_back(cursor);break;
        }
        case Op::sequence_aggregate: {
            const auto sequence=std::get<std::shared_ptr<Aggregate>>(pop());
            stack.push_back(sequence_aggregate(values,sequence,static_cast<SequenceAggregate>(instruction.operand),options)); break;
        }
        case Op::sequence_partial:
            stack.emplace_back(sequence_partial(values,instruction.type,std::get<std::shared_ptr<Aggregate>>(pop()),options)); break;
        case Op::sequence_cartesian_value: case Op::sequence_zip_value: {
            const auto callable=std::get<std::shared_ptr<Aggregate>>(pop());
            const auto count=(instruction.operand>>16)+2;
            std::vector<std::shared_ptr<Aggregate>> sources(count);
            for (auto i=count;i>0;--i) sources[i-1]=std::get<std::shared_ptr<Aggregate>>(pop());
            stack.emplace_back(instruction.op==Op::sequence_cartesian_value ? sequence_cartesian(values,instruction.type,std::move(sources),0,options,callable) : sequence_zip(values,instruction.type,std::move(sources),0,options,callable)); break;
        }
        case Op::sequence_cartesian: case Op::sequence_zip: {
            const auto count=(instruction.operand>>9)+2;
            std::vector<std::shared_ptr<Aggregate>> sources(count);
            for (auto i=count;i>0;--i) sources[i-1]=std::get<std::shared_ptr<Aggregate>>(pop());
            stack.emplace_back(instruction.op==Op::sequence_cartesian ? sequence_cartesian(values,instruction.type,std::move(sources),instruction.operand&511U,options) : sequence_zip(values,instruction.type,std::move(sources),instruction.operand&511U,options)); break;
        }
        case Op::sequence_predicate: case Op::sequence_predicate_value: {
            const bool dynamic=instruction.op==Op::sequence_predicate_value;
            const auto callable=dynamic ? std::get<std::shared_ptr<Aggregate>>(pop()) : std::shared_ptr<Aggregate>{};
            const auto source=std::get<std::shared_ptr<Aggregate>>(pop());
            stack.push_back(sequence_predicate(values,source,dynamic ? 0 : instruction.operand&255U,static_cast<PredicateQuery>(instruction.operand>>(dynamic ? 16 : 8)),options,callable)); break;
        }
        case Op::sequence_select: case Op::sequence_where: case Op::sequence_flatmap: case Op::sequence_takewhile: case Op::sequence_skipwhile:
        case Op::sequence_select_value: case Op::sequence_where_value: case Op::sequence_flatmap_value: case Op::sequence_takewhile_value: case Op::sequence_skipwhile_value: {
            const bool dynamic=instruction.op==Op::sequence_select_value || instruction.op==Op::sequence_where_value || instruction.op==Op::sequence_flatmap_value
                || instruction.op==Op::sequence_takewhile_value || instruction.op==Op::sequence_skipwhile_value;
            const auto callable=dynamic ? std::get<std::shared_ptr<Aggregate>>(pop()) : std::shared_ptr<Aggregate>{};
            const auto source=std::get<std::shared_ptr<Aggregate>>(pop());
            const auto method=instruction.op==Op::sequence_where || instruction.op==Op::sequence_where_value ? SequenceTransform::where
                : instruction.op==Op::sequence_flatmap || instruction.op==Op::sequence_flatmap_value ? SequenceTransform::flatmap
                : instruction.op==Op::sequence_takewhile || instruction.op==Op::sequence_takewhile_value ? SequenceTransform::take_while
                : instruction.op==Op::sequence_skipwhile || instruction.op==Op::sequence_skipwhile_value ? SequenceTransform::skip_while : SequenceTransform::select;
            stack.emplace_back(sequence_transform(values,static_cast<Type>(instruction.operand>>(dynamic ? 16 : 8)),source,dynamic ? 0 : instruction.operand&255U,method,options,callable)); break;
        }
        case Op::sequence_default: {
            auto fallback=pop(); const auto source=std::get<std::shared_ptr<Aggregate>>(pop());
            stack.emplace_back(sequence_default(values,instruction.type,source,std::move(fallback),options)); break;
        }
        case Op::sequence_set: {
            const auto method=static_cast<SequenceSetMethod>(instruction.operand&255U);const auto policy=(instruction.operand>>8U) ? std::get<std::shared_ptr<Aggregate>>(pop()) : std::shared_ptr<Aggregate>{};
            const auto second=sequence_set_binary(method) ? std::get<std::shared_ptr<Aggregate>>(pop()) : std::shared_ptr<Aggregate>{};const auto first=std::get<std::shared_ptr<Aggregate>>(pop());
            stack.emplace_back(sequence_set(values,instruction.type,method,first,second,policy,options));break;
        }
        case Op::sequence_equal: {
            const auto policy=instruction.operand ? std::get<std::shared_ptr<Aggregate>>(pop()) : std::shared_ptr<Aggregate>{};
            const auto second=std::get<std::shared_ptr<Aggregate>>(pop()); const auto first=std::get<std::shared_ptr<Aggregate>>(pop());
            stack.emplace_back(sequence_equal(values,first,second,options,policy)); break;
        }
        case Op::sequence_concat: {
            const auto second=std::get<std::shared_ptr<Aggregate>>(pop()); const auto first=std::get<std::shared_ptr<Aggregate>>(pop());
            stack.emplace_back(sequence_concat(values,instruction.type,first,second,options)); break;
        }
        case Op::sequence_slice: {
            const auto count=std::get<std::int32_t>(pop()); const auto sequence=std::get<std::shared_ptr<Aggregate>>(pop());
            stack.emplace_back(sequence_slice(values,instruction.type,sequence,static_cast<SequenceSlice>(instruction.operand),count,options)); break;
        }
        case Op::sequence_query: {
            const auto method=static_cast<SequenceQuery>(instruction.operand&255U);const auto policy=method==SequenceQuery::contains_comparer ? std::get<std::shared_ptr<Aggregate>>(pop()) : std::shared_ptr<Aggregate>{};
            const auto argument=sequence_query_index(method) || sequence_query_contains(method) ? pop() : Value{std::int32_t{0}};
            const auto sequence=std::get<std::shared_ptr<Aggregate>>(pop());
            stack.push_back(sequence_query(values,sequence,method,argument,options,policy)); break;
        }
        case Op::sequence_count: case Op::sequence_array: case Op::sequence_list: {
            const auto sequence=std::get<std::shared_ptr<Aggregate>>(pop());
            stack.push_back(sequence_collect(values,sequence,instruction.op==Op::sequence_count ? Type::invalid : static_cast<Type>(instruction.operand),options)); break;
        }
        case Op::encoding_call: {
            const auto count=native_resource_parameters(program,instruction.type,instruction.operand).size();
            std::vector<Value> arguments(count);for(auto i=count;i>0;--i){arguments[i-1]=std::move(stack.back());stack.pop_back();}
            auto result=native_resource_invoke(encodings,values,files,instruction.type,instruction.operand,arguments,options);
            if(native_resource_result(program,instruction.type,instruction.operand)!=Type::unit)stack.push_back(std::move(result));break;
        }
        case Op::school_ip: {
            const auto method=static_cast<SchoolIPMethod>(instruction.operand&255U);
            const auto count=school_ip_parameters(instruction.type,method).size(); std::array<Value,2> arguments;
            for (auto i=count;i>0;--i) arguments[i-1]=pop();
            const auto generated=school_ip_generator(method) ? static_cast<Type>(instruction.operand>>8) : Type::invalid;
            auto result=invoke_school_ip(values,instruction.type,method,generated,std::span<const Value>(arguments.data(),count),options);
            if (school_ip_result(instruction.type,type_info(program,instruction.type),method,generated)!=Type::unit) stack.push_back(std::move(result));
            break;
        }
        case Op::school_minmax: {
            const auto sequence=std::get<std::shared_ptr<Aggregate>>(pop());
            stack.emplace_back(school_minmax(values,sequence,static_cast<Type>(instruction.operand),options)); break;
        }
        case Op::database_null:
            stack.push_back(values.database_null(instruction.type));
            break;
        case Op::countries_call: {
            const auto method=static_cast<CountriesMethod>(instruction.operand);
            const auto& shape=type_info(program,instruction.type);
            std::vector<Value> arguments(countries_parameters(program.types,instruction.type,shape,method).size());
            for(auto i=arguments.rbegin();i!=arguments.rend();++i)*i=pop();
            stack.push_back(countries_invoke(values,files,options,instruction.type,method,arguments));
            break;
        }
        case Op::reflection_call: {
            const auto method=static_cast<ReflectionMethod>(instruction.operand);
            const auto signature=*reflection_signature(program.types,instruction.type,method);
            std::vector<Value> arguments(signature.parameters.size());
            for(auto argument=arguments.rbegin();argument!=arguments.rend();++argument)*argument=pop();
            auto result=reflection_invoke(values,instruction.type,method,arguments,options);
            if(signature.result!=Type::unit)stack.push_back(std::move(result));
            break;
        }
        case Op::utils_eval_object: {
            const auto expression=pop();
            stack.push_back(utils_eval_object(values,expression,instruction.type,static_cast<Type>(instruction.operand),options));
            break;
        }
        case Op::utils_record_bytes: {
            const auto object=pop();
            stack.push_back(utils_record_to_bytes(values,instruction.type,object,options));
            break;
        }
        case Op::guid_call: {
            const auto method=static_cast<GuidMethod>(instruction.operand);
            const auto bytes=type_info(program,instruction.type).element;
            std::vector<Value> arguments(guid_parameters(instruction.type,bytes,method).size());
            for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();
            stack.push_back(guid_invoke(values,instruction.type,method,arguments));
            break;
        }
        case Op::date_offset_call: {
            const auto method=static_cast<OffsetMethod>(instruction.operand);
            std::vector<Value> arguments(offset_parameters(program.types,instruction.type,method).size());
            for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();
            stack.push_back(offset_invoke(values,instruction.type,method,arguments));
            break;
        }
        case Op::sql_scalar_call: {
            const auto method=static_cast<SqlScalarMethod>(instruction.operand);
            const auto underlying=type_info(program,instruction.type).element;
            std::vector<Value> arguments(sql_scalar_parameters(instruction.type,underlying,method).size());
            for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();
            stack.push_back(sql_scalar_invoke(values,instruction.type,method,arguments));
            break;
        }
        case Op::sql_decimal_call: {
            const auto method=static_cast<SqlDecimalMethod>(instruction.operand);
            const auto& shape=type_info(program,instruction.type);
            std::vector<Value> arguments(sql_decimal_parameters(instruction.type,shape,method).size());
            for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();
            stack.push_back(sql_decimal_invoke(values,instruction.type,method,arguments));
            break;
        }
        case Op::sql_money_call: {
            const auto method=static_cast<SqlMoneyMethod>(instruction.operand);
            const auto& shape=type_info(program,instruction.type);
            std::vector<Value> arguments(sql_money_parameters(instruction.type,shape,method).size());
            for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();
            stack.push_back(sql_money_invoke(values,instruction.type,method,arguments));
            break;
        }
        case Op::sql_date_time_call: {
            const auto method=static_cast<SqlDateTimeMethod>(instruction.operand);
            const auto& shape=type_info(program,instruction.type);
            std::vector<Value> arguments(sql_date_time_parameters(instruction.type,shape,method).size());
            for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();
            stack.push_back(sql_date_time_invoke(values,instruction.type,method,arguments));
            break;
        }
        case Op::sql_guid_call: {
            const auto method=static_cast<SqlGuidMethod>(instruction.operand);
            const auto& shape=type_info(program,instruction.type);
            std::vector<Value> arguments(sql_guid_parameters(instruction.type,shape,method).size());
            for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();
            stack.push_back(sql_guid_invoke(values,instruction.type,method,arguments));
            break;
        }
        case Op::sql_binary_call: {
            const auto method=static_cast<SqlBinaryMethod>(instruction.operand);
            const auto& shape=type_info(program,instruction.type);
            std::vector<Value> arguments(sql_binary_parameters(instruction.type,shape,method).size());
            for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();
            stack.push_back(sql_binary_invoke(values,instruction.type,method,arguments));
            break;
        }
        case Op::utils_benchmark: {
            const auto repeats=std::get<std::int32_t>(pop());
            const auto callback=std::get<std::shared_ptr<Aggregate>>(pop());
            const auto location=instruction.location;
            const auto elapsed=timing.benchmark(repeats,[&]{
                values.location=location;
                (void)values.invoke_value(callback,{});
            },location,options);
            stack.emplace_back(elapsed);
            break;
        }
        case Op::client_server_run: {
            const auto callback=std::get<std::shared_ptr<Aggregate>>(pop());
            const auto port=std::get<std::int32_t>(globals[program.client_server->port]->value);
            const auto location=instruction.location;
            sockets.serve(port,type_info(program,instruction.type).element==Type::string,
                [&](std::u16string text){
                    values.location=location;
                    const std::array<Value,1> arguments{std::move(text)};
                    return values.invoke_value(callback,arguments);
                },location,options);
            break;
        }
        case Op::school_table_new: {
            const auto count=std::get<std::int32_t>(pop());
            if (count<0 || count>30) trap(instruction,RuntimeError::school_table_variables);
            stack.emplace_back(values.matrix(instruction.type,static_cast<std::int32_t>(std::uint32_t{1}<<count),count+1)); break;
        }
        case Op::school_table_print: {
            const auto names=pop(); const auto filter=std::get<std::int32_t>(pop()); const auto table=std::get<std::shared_ptr<Aggregate>>(pop());
            school_table_print(table,filter,names,instruction.location,services); break;
        }
        case Op::tuple_literal: case Op::school_pair: {
            const auto& fields=type_info(program,instruction.type).fields;
            auto tuple=std::make_shared<Aggregate>(); tuple->type=instruction.type; tuple->items.resize(fields.size());
            if (instruction.op==Op::school_pair) {
                const auto b=std::get<std::int64_t>(pop()),a=std::get<std::int64_t>(pop());
                const auto [gcd,lcm]=school_pair_values(a,b,instruction.location);
                tuple->items[0]=values.cell(Type::int64,gcd); tuple->items[1]=values.cell(Type::int64,lcm);
            } else for (auto i=fields.size();i>0;--i) tuple->items[i-1]=values.cell(fields[i-1].type,values.copy(pop()));
            stack.emplace_back(std::move(tuple)); break;
        }
        case Op::school_fold: {
            const auto array=std::get<std::shared_ptr<Aggregate>>(pop());
            stack.push_back(school_fold(values,array,static_cast<SchoolFold>(instruction.operand),options)); break;
        }
        case Op::replace_last: {
            const auto target=pop(),source=pop(); const auto receiver=std::get<std::shared_ptr<Cell>>(pop());
            school_replace_last(values,receiver,source,target,options); break;
        }
        case Op::swap_substrings: {
            const auto second=pop(),first=pop(); const auto receiver=std::get<std::shared_ptr<Cell>>(pop());
            school_swap_substr(values,receiver,first,second,options); break;
        }
        case Op::replace_many: {
            const auto target=std::get<std::shared_ptr<Aggregate>>(pop()),source=std::get<std::shared_ptr<Aggregate>>(pop());
            const auto text=pop(); stack.push_back(school_replace_many(values,text,source,target,instruction.type,static_cast<Type>(instruction.operand),options)); break;
        }
        case Op::school_list: {
            const auto method=static_cast<SchoolList>(instruction.operand);
            const auto count=school_list_parameters(method,instruction.type,type_info(program,instruction.type).element).size();
            std::array<Value,2> arguments;
            for (std::size_t i=count;i>0;--i) arguments[i-1]=pop();
            stack.push_back(invoke_school_list(values,school,method,instruction.type,std::span<const Value>(arguments.data(),count),options)); break;
        }
        case Op::string_array: {
            const auto method=static_cast<StringArray>(instruction.operand);
            const auto parameter=string_array_parameter(method) ? pop() : Value{std::int32_t{0}};
            const auto source=pop(); stack.emplace_back(make_string_array(values,instruction.type,method,source,parameter,options)); break;
        }
        case Op::string_read: {
            const auto original=static_cast<StringRead>(instruction.operand); const auto method=string_read_base(original);
            const bool member=string_read_member(original);
            const auto result=string_read_try(method) ? std::get<std::shared_ptr<Cell>>(pop()) : std::shared_ptr<Cell>{};
            const auto cursor=std::get<std::shared_ptr<Cell>>(pop()); const auto source=pop();
            const auto start=std::get<std::int32_t>(cursor->value);
            if (member && start==INT32_MAX) trap(instruction,RuntimeError::integer_overflow);
            const auto initial=member ? start+1 : start;
            if (method==StringRead::integer) {
                const auto [number,position]=stdlib::read_string_integer(source,initial,instruction.location,options);
                values.write(cursor,member ? position-1 : position); stack.emplace_back(number); break;
            }
            auto [word,position]=stdlib::read_string_word(source,initial,instruction.location,options,method==StringRead::is_empty);
            if (!member && position!=start) values.write(cursor,position);
            if (method==StringRead::is_empty) { stack.emplace_back(static_cast<std::size_t>(position)>string_text(source).size()); break; }
            if (method==StringRead::word) {
                if (member) values.write(cursor,position-1);
                stack.emplace_back(std::move(word)); break;
            }
            if (method==StringRead::real) {
                const std::array<Value,1> arguments{std::move(word)};
                const auto number=*stdlib::invoke_text(stdlib::Function::str_to_real,arguments,instruction.location);
                if (member) values.write(cursor,position-1);
                stack.emplace_back(number); break;
            }
            const auto parsed=stdlib::try_parse_number(string_read_number(method),Value{std::move(word)},instruction.location);
            if (parsed) values.write(result,*parsed); else if (method==StringRead::try_real) values.write(result,0.0);
            if (!parsed) values.write(cursor,start);
            stack.emplace_back(parsed.has_value()); break;
        }
        case Op::convert_string: {
            const auto target=std::get<std::shared_ptr<Cell>>(pop()); const auto source=pop();
            values.write(target,instruction.type==Type::string ? source : Value{format_field(source,0,std::nullopt,instruction.location)}); break;
        }
        case Op::try_parse: case Op::val: {
            const auto code=instruction.op==Op::val ? std::get<std::shared_ptr<Cell>>(pop()) : std::shared_ptr<Cell>{};
            const auto target=std::get<std::shared_ptr<Cell>>(pop()); const auto source=pop();
            const auto parsed=stdlib::try_parse_number(instruction.type,source,instruction.location,instruction.operand!=0 || static_cast<bool>(code),static_cast<bool>(code));
            if (parsed) { account_number(*parsed); values.write(target,*parsed); }
            else if (instruction.type!=Type::integer) values.write(target,values.zero(instruction.type));
            if (code) values.write(code,std::int32_t{parsed ? 0 : 1}); else stack.emplace_back(parsed.has_value());
            break;
        }
        case Op::try_read: {
            const auto message=pop(); const auto target=std::get<std::shared_ptr<Cell>>(pop());
            try {
                if (std::holds_alternative<NilString>(message) || !string_text(message).empty()) {
                    write(output_scalar(message,instruction),instruction);
                    const auto& delimiter=delimiter_value();
                    if (std::holds_alternative<NilString>(delimiter) || !string_text(delimiter).empty())
                        write(output_scalar(delimiter,instruction),instruction);
                }
                const auto value=console.read(instruction.type,instruction.location); account_number(value); values.write(target,value);
                stack.emplace_back(true);
            } catch (const Error& error) {
                // Resource limits, cancellation and VM faults remain uncatchable by language helpers.
                if (error.code!="E_INPUT" && error.code!="E_OUTPUT") throw;
                stack.emplace_back(false);
            }
            break;
        }
        case Op::type_operation: {
            const auto value=pop();
            if(instruction.operand>=static_cast<unsigned>(TypeOperation::name)){
                stack.push_back(reflected_type_property(program,std::get<ReflectedType>(value),static_cast<TypeOperation>(instruction.operand),instruction.location,options));break;
            }
            const auto descriptor=reflected_value_type(program,value,instruction.type,instruction.location,options);
            if(instruction.operand==static_cast<unsigned>(TypeOperation::value_name))stack.emplace_back(reflected_type_name(program,descriptor,instruction.location,options));
            else {if(descriptor.target==Type::invalid)trap(instruction,RuntimeError::nil_reference);stack.emplace_back(descriptor);}break;
        }
        case Op::object_text: {
            if(instruction.operand==static_cast<unsigned>(ObjectTextMode::virtual_to_string)){
                stack.push_back(object_method_to_string(values,pop(),options));
                break;
            }
            if(instruction.operand==static_cast<unsigned>(ObjectTextMode::framework)){
                stack.emplace_back(framework_object_text(values,pop(),instruction.type,options));
                break;
            }
            const auto width=instruction.operand ? std::get<std::int32_t>(pop()) : 0;
            const auto value=pop();
            stack.emplace_back(pad_field(output_object(value,instruction.type,instruction),width,instruction.location));
            break;
        }
        case Op::write_matrix: {
            const auto digits=instruction.operand ? std::optional<std::int32_t>{std::get<std::int32_t>(pop())} : std::nullopt;
            const auto width=std::get<std::int32_t>(pop()); const auto matrix=std::get<std::shared_ptr<Aggregate>>(pop());
            if (matrix->nil) trap(instruction,RuntimeError::nil_reference);
            for (std::size_t r=0;r<matrix->rows;++r) {
                if ((r&255U)==0 && options.cancelled && options.cancelled()) trap(instruction,RuntimeError::cancelled);
                for (std::size_t c=0;c<matrix->columns;++c) {
                    if ((c&255U)==0 && options.cancelled && options.cancelled()) trap(instruction,RuntimeError::cancelled);
                    const auto& value=matrix->items[r*matrix->columns+c]->value;
                    write(digits ? format_field(value,width,digits,instruction.location)
                        : pad_field(output_object(value,type_info(program,instruction.type).element,instruction),width,instruction.location),instruction);
                    write(u" ",instruction);
                }
                write(u"\n",instruction);
            }
            break;
        }
        case Op::array_query: {
            const auto query=static_cast<ArrayQuery>(instruction.operand);
            const auto dimension=query==ArrayQuery::rank ? 0 : std::get<std::int32_t>(pop());
            const auto array=std::get<std::shared_ptr<Aggregate>>(pop());
            if (array->nil) {
                if (query!=ArrayQuery::length_or_zero) trap(instruction,RuntimeError::nil_reference);
                stack.emplace_back(std::int32_t{0}); break;
            }
            const auto rank=type_info(program,instruction.type).rank;
            if (query==ArrayQuery::rank) { stack.emplace_back(static_cast<std::int32_t>(rank)); break; }
            if (dimension<0 || static_cast<unsigned>(dimension)>=rank) trap(instruction,RuntimeError::index_bounds);
            const auto size=rank==1 ? array->items.size() : dimension==0 ? array->rows : array->columns;
            stack.emplace_back(query==ArrayQuery::lower_bound ? std::int32_t{0} : static_cast<std::int32_t>(size)-(query==ArrayQuery::upper_bound ? 1 : 0));
            break;
        }
        case Op::console_output: {
            std::vector<Value> arguments(instruction.operand/2);
            for (auto i=arguments.size();i>0;--i) arguments[i-1]=pop();
            for (const auto& value:arguments) write(compound(value_type(value))
                ? output_object(value,value_type(value),instruction) : output_scalar(value,instruction),instruction);
            if (instruction.operand&1U) write(u"\n",instruction);
            break;
        }
        case Op::read_console: {
            std::vector<std::shared_ptr<Cell>> targets(instruction.operand/2);
            for (auto i=targets.size();i>0;--i) targets[i-1]=std::get<std::shared_ptr<Cell>>(pop());
            for (const auto& target:targets) {
                const auto value=short_string(target->type)
                    ? Value{console.read_short_string(static_cast<std::int32_t>(short_string_capacity(target->type)),instruction.location)}
                    : console.read(target->type,instruction.location);
                account_number(value); values.write(target,value);
            }
            if (instruction.operand&1U) console.skip_line(instruction.location);
            break;
        }
        case Op::read_array: {
            const auto target=std::get<std::shared_ptr<Aggregate>>(pop());
            if (target->nil) trap(instruction,RuntimeError::nil_reference);
            for (const auto& cell:target->items) { const auto value=console.read(cell->type,instruction.location); account_number(value); values.write(cell,value); }
            console.skip_line(instruction.location); break;
        }
        case Op::bit_not: {
            const auto value=pop();
            if (instruction.type==Type::big_integer) {
                Value result=big_unary(instruction.op,std::get<BigInteger>(value),instruction.location,options);
                account_number(result,std::span<const Value>(&value,1)); stack.push_back(std::move(result)); break;
            }
            stack.push_back(std::visit([&](const auto& n)->Value {
                using T=std::decay_t<decltype(n)>;
                if constexpr (std::is_integral_v<T> && !std::is_same_v<T,bool> && !std::is_same_v<T,char16_t>) {
                    using U=std::make_unsigned_t<T>;
                    return std::bit_cast<T>(static_cast<U>(~std::bit_cast<U>(n)));
                } else trap(instruction,RuntimeError::invalid_bytecode);
            },value));
            break;
        }
        case Op::bit_and: case Op::bit_or: case Op::bit_xor: {
            const auto right=pop(), left=pop();
            if (instruction.type==Type::big_integer) {
                Value result=big_binary(instruction.op,std::get<BigInteger>(left),std::get<BigInteger>(right),instruction.location,options);
                const std::array<Value,2> inputs{left,right}; account_number(result,inputs); stack.push_back(std::move(result)); break;
            }
            stack.push_back(std::visit([&](const auto& a)->Value {
                using T=std::decay_t<decltype(a)>;
                if constexpr (std::is_same_v<T,bool>) return a!=std::get<bool>(right);
                else if constexpr (std::is_integral_v<T> && !std::is_same_v<T,char16_t>) {
                    using U=std::make_unsigned_t<T>;
                    const auto x=std::bit_cast<U>(a), y=std::bit_cast<U>(std::get<T>(right));
                    const auto bits=instruction.op==Op::bit_and ? x&y : instruction.op==Op::bit_or ? x|y : x^y;
                    return std::bit_cast<T>(static_cast<U>(bits));
                } else trap(instruction,RuntimeError::invalid_bytecode);
            },left));
            break;
        }
        case Op::shift_left: case Op::shift_right: {
            const auto count=std::get<std::int32_t>(pop()); const auto value=pop();
            if (instruction.type==Type::big_integer) {
                Value result=big_shift(instruction.op,std::get<BigInteger>(value),count,instruction.location,options);
                account_number(result,std::span<const Value>(&value,1)); stack.push_back(std::move(result)); break;
            }
            stack.push_back(std::visit([&](const auto& n)->Value {
                using T=std::decay_t<decltype(n)>;
                if constexpr (std::is_same_v<T,std::int32_t> || std::is_same_v<T,std::int64_t>
                    || std::is_same_v<T,std::uint32_t> || std::is_same_v<T,std::uint64_t>) {
                    using U=std::make_unsigned_t<T>;
                    constexpr unsigned width=sizeof(T)*8U;
                    const auto shift=static_cast<std::uint32_t>(count)&(width-1U);
                    const auto bits=std::bit_cast<U>(n);
                    U result=instruction.op==Op::shift_left ? static_cast<U>(bits<<shift) : static_cast<U>(bits>>shift);
                    if constexpr (std::is_signed_v<T>)
                        if (instruction.op==Op::shift_right && n<0 && shift) result|=static_cast<U>(~U{0}<<(width-shift));
                    return std::bit_cast<T>(result);
                } else trap(instruction,RuntimeError::invalid_bytecode);
            },value));
            break;
        }
        case Op::write_array: {
            const auto delimiter=pop(); const auto sequence=std::get<std::shared_ptr<Aggregate>>(pop());
            if (sequence->nil && (instruction.operand&2U)) trap(instruction,RuntimeError::nil_reference);
            if (type_info(program,instruction.type).rank==2) {
                for (std::size_t r=0;r<sequence->rows;++r) {
                    if ((r&255U)==0 && options.cancelled && options.cancelled()) trap(instruction,RuntimeError::cancelled);
                    for (std::size_t c=0;c<sequence->columns;++c) {
                        if ((c&255U)==0 && options.cancelled && options.cancelled()) trap(instruction,RuntimeError::cancelled);
                        write(output_object(sequence->items[r*sequence->columns+c]->value,type_info(program,instruction.type).element,instruction),instruction);
                        write(output_scalar(delimiter,instruction),instruction);
                    }
                    write(u"\n",instruction);
                }
                if (instruction.operand&1U) write(u"\n",instruction);
                break;
            }
            for (std::size_t i=0;i<sequence->items.size();++i) {
                if ((i&255U)==0 && options.cancelled && options.cancelled()) trap(instruction,RuntimeError::cancelled);
                if (i) write(output_scalar(delimiter,instruction),instruction);
                write(output_object(sequence->items[i]->value,type_info(program,instruction.type).element,instruction),instruction);
            }
            if (instruction.operand&1U) write(u"\n",instruction);
            break;
        }
        case Op::swap_values: {
            const auto right=std::get<std::shared_ptr<Cell>>(pop()), left=std::get<std::shared_ptr<Cell>>(pop());
            const auto saved=values.copy(left->value);
            values.write(left,right->value); values.write(right,saved); break;
        }
        case Op::sequence_mutate: {
            const auto method=static_cast<SequenceMutation>(instruction.operand);
            const auto second=mutation_indices(method) ? std::int64_t(std::get<std::int32_t>(pop())) : 0;
            const auto first=mutation_indices(method) ? std::int64_t(std::get<std::int32_t>(pop())) : 0;
            const auto receiver=pop();
            std::shared_ptr<Cell> text_cell;
            std::shared_ptr<Aggregate> sequence;
            std::size_t size;
            if (instruction.type==Type::string) {
                text_cell=std::get<std::shared_ptr<Cell>>(receiver);
                if (std::holds_alternative<NilString>(text_cell->value)) trap(instruction,RuntimeError::nil_reference);
                size=string_text(text_cell->value).size();
            } else {
                sequence=std::get<std::shared_ptr<Aggregate>>(receiver);
                if (sequence->nil) trap(instruction,RuntimeError::nil_reference);
                size=sequence->items.size();
            }
            std::size_t start=0, count=size;
            if (method==SequenceMutation::reverse_range) {
                const auto index=first-(instruction.type==Type::string ? 1 : 0);
                if (index<0 || second<0 || static_cast<std::uint64_t>(index)>size || static_cast<std::uint64_t>(second)>size-static_cast<std::size_t>(index))
                    trap(instruction,instruction.type==Type::string ? RuntimeError::string_slice : RuntimeError::index_bounds);
                start=static_cast<std::size_t>(index); count=static_cast<std::size_t>(second);
            }
            auto exchange=[&](std::size_t a,std::size_t b) {
                const auto saved=values.copy(sequence->items[a]->value);
                values.write(sequence->items[a],sequence->items[b]->value); values.write(sequence->items[b],saved);
            };
            if (method==SequenceMutation::swap_indices) {
                if (first<0 || second<0 || static_cast<std::uint64_t>(first)>=size || static_cast<std::uint64_t>(second)>=size)
                    trap(instruction,RuntimeError::index_bounds);
                exchange(static_cast<std::size_t>(first),static_cast<std::size_t>(second));
            } else if (method==SequenceMutation::shuffle || method==SequenceMutation::shuffle_result) {
                for (auto i=size;i>1;--i) {
                    if ((i&255U)==0 && options.cancelled && options.cancelled()) trap(instruction,RuntimeError::cancelled);
                    exchange(i-1,static_cast<std::size_t>(random.range(0,static_cast<std::int32_t>(i),instruction.location)));
                }
            } else if (text_cell) {
                auto text=string_text(text_cell->value);
                std::reverse(text.begin()+static_cast<std::ptrdiff_t>(start),text.begin()+static_cast<std::ptrdiff_t>(start+count));
                values.write(text_cell,text);
            } else {
                if (type_info(program,instruction.type).kind==CompoundKind::list) ++sequence->version;
                for (std::size_t i=0;i<count/2;++i) {
                    if ((i&255U)==0 && options.cancelled && options.cancelled()) trap(instruction,RuntimeError::cancelled);
                    exchange(start+i,start+count-i-1);
                }
            }
            if (mutation_result(method)) stack.push_back(receiver);
            break;
        }
        case Op::random_array: case Op::fill_random_array: {
            const auto method=static_cast<RandomArrayMethod>(instruction.operand);
            const auto count=random_array_parameters(method).size();
            std::array<Value,3> parameters;
            for (auto i=count;i>0;--i) parameters[i-1]=pop();
            std::shared_ptr<Aggregate> target;
            if (instruction.op==Op::random_array) {
                const auto length=std::get<std::int32_t>(pop());
                if (type_info(program,instruction.type).rank==2) target=values.matrix(instruction.type,std::get<std::int32_t>(pop()),length);
                else {
                    if (length<0) trap(instruction,RuntimeError::array_length);
                    target=values.array(instruction.type,static_cast<std::size_t>(length));
                }
            } else {
                target=std::get<std::shared_ptr<Aggregate>>(pop());
                if (target->nil) trap(instruction,RuntimeError::nil_reference);
            }
            const auto id=random_signature(method);
            std::size_t sampled=0;
            for (const auto& cell:target->items) {
                if ((sampled++&255U)==0 && options.cancelled && options.cancelled()) trap(instruction,RuntimeError::cancelled);
                Value value;
                if (method==RandomArrayMethod::scaled_real) {
                    const auto sample=stdlib::invoke(id,{},instruction.location,services);
                    const auto number=std::get<double>(sample)*(std::get<double>(parameters[1])-std::get<double>(parameters[0]));
                    if (std::isnan(number)) trap(instruction,RuntimeError::math_domain);
                    if (!std::isfinite(number)) trap(instruction,RuntimeError::real_overflow);
                    value=number;
                } else value=stdlib::invoke(id,std::span<const Value>(parameters.data(),count),instruction.location,services);
                values.write(cell,value);
            }
            if (instruction.op==Op::random_array) stack.emplace_back(target);
            break;
        }
        case Op::set_character: {
            const auto ch=std::get<char16_t>(pop());
            const auto position=std::get<std::int32_t>(pop());
            const auto target=std::get<std::shared_ptr<Cell>>(pop());
            if (short_string(instruction.type)) {
                const std::array<Value,4> args{target->value,position,static_cast<std::int32_t>(short_string_capacity(instruction.type)),ch};
                values.write(target,*stdlib::invoke_text(stdlib::Function::set_short_string_char,args,instruction.location));
                break;
            }
            const auto index=std::int64_t(position)-1;
            if (std::holds_alternative<NilString>(target->value)) trap(instruction,RuntimeError::nil_reference);
            auto text=string_text(target->value);
            if (index<0 || static_cast<std::size_t>(index)>=text.size()) trap(instruction,RuntimeError::index_bounds);
            text[static_cast<std::size_t>(index)]=ch; values.write(target,std::move(text)); break;
        }
        case Op::iteration_version: case Op::iteration_check: {
            const auto expected=instruction.op==Op::iteration_check ? std::get<std::int64_t>(pop()) : 0;
            const auto value=pop();
            if (instruction.type==Type::string) {
                if (std::holds_alternative<NilString>(value)) trap(instruction,RuntimeError::nil_reference);
                if (instruction.op==Op::iteration_version) stack.emplace_back(std::int64_t{0});
                break;
            }
            const auto sequence=std::get<std::shared_ptr<Aggregate>>(value);
            if (sequence->nil) trap(instruction,RuntimeError::nil_reference);
            if (type_info(program,instruction.type).kind==CompoundKind::sequence) sequence_check(sequence,instruction.location);
            const auto version=static_cast<std::int64_t>(sequence->version);
            if (instruction.op==Op::iteration_version) stack.emplace_back(version);
            else if (type_info(program,instruction.type).kind==CompoundKind::list && version!=expected)
                trap(instruction,RuntimeError::collection_changed);
            break;
        }
        case Op::linked_call: {
            const auto method = static_cast<LinkedMethod>(instruction.operand);
            const auto& info = type_info(program,instruction.type);
            const auto parameters = linked_parameters(instruction.type,info,method);
            std::vector<Value> arguments(parameters.size());
            for (std::size_t i=arguments.size();i>0;--i) arguments[i-1] = pop();
            if (method == LinkedMethod::construct) {
                if (info.kind == CompoundKind::single_node) stack.emplace_back(linked.node(instruction.type,arguments[0],{},std::get<std::shared_ptr<Aggregate>>(arguments[1])));
                else stack.emplace_back(linked.node(instruction.type,arguments[0],std::get<std::shared_ptr<Aggregate>>(arguments[1]),std::get<std::shared_ptr<Aggregate>>(arguments[2])));
                break;
            }
            const auto target = linked.require(std::get<std::shared_ptr<Aggregate>>(pop()));
            auto reference = [&](std::shared_ptr<Aggregate> node, Type type) {
                if (node) stack.emplace_back(std::move(node)); else stack.push_back(values.zero(type));
            };
            switch (method) {
            case LinkedMethod::first: reference(target->links->prev.lock(),info.key); break;
            case LinkedMethod::last: reference(target->links->next.lock(),info.key); break;
            case LinkedMethod::prev: reference(target->links->prev.lock(),instruction.type); break;
            case LinkedMethod::next: reference(target->links->next.lock(),instruction.type); break;
            case LinkedMethod::set_next: {
                auto next = std::get<std::shared_ptr<Aggregate>>(arguments[0]);
                if (next->nil) target->links->next.reset(); else target->links->next=next;
                break;
            }
            case LinkedMethod::value: stack.push_back(values.copy(target->items[0]->value)); break;
            case LinkedMethod::set_value: values.write(target->items[0],arguments[0]); break;
            case LinkedMethod::add_first: case LinkedMethod::add_last: linked.add(target,arguments[0],method==LinkedMethod::add_first); break;
            case LinkedMethod::remove_first: case LinkedMethod::remove_last: linked.remove_end(target,method==LinkedMethod::remove_first); break;
            case LinkedMethod::add_before: case LinkedMethod::add_after:
                linked.insert(target,std::get<std::shared_ptr<Aggregate>>(arguments[0]),arguments[1],method==LinkedMethod::add_before); break;
            case LinkedMethod::remove: linked.remove(target,std::get<std::shared_ptr<Aggregate>>(arguments[0])); break;
            case LinkedMethod::to_string: case LinkedMethod::print: case LinkedMethod::println: {
                std::u16string text;
                for (auto node=target->links->prev.lock();node;node=node->links->next.lock()) {
                    if (steps++ >= options.instruction_limit) trap(instruction,RuntimeError::instruction_limit);
                    if (options.cancelled && options.cancelled()) trap(instruction,RuntimeError::cancelled);
                    // Original Collections.LinkedList.ToString replaces the result on each node.
                    text.clear(); append_collection_text(values,text,node->items[0]->value,instruction,options);
                }
                if (method==LinkedMethod::to_string) stack.emplace_back(std::move(text));
                else { write(text,instruction); if (method==LinkedMethod::println) write(u"\n",instruction); }
                break;
            }
            case LinkedMethod::construct: break;
            }
            break;
        }
        case Op::association_call: {
            const auto method = static_cast<AssociationMethod>(instruction.operand);
            const auto& info = type_info(program,instruction.type);
            const auto parameters = association_parameters(info,method);
            std::vector<Value> arguments(parameters.size());
            for (std::size_t i=arguments.size();i>0;--i) arguments[i-1] = pop();
            const auto target = std::get<std::shared_ptr<Aggregate>>(pop());
            if (target->nil) trap(instruction,RuntimeError::nil_reference);
            if (method == AssociationMethod::get || method == AssociationMethod::set) {
                auto found = target->items.size();
                for (std::size_t i=0;i<target->items.size();i+=2) if (values.equal(target->items[i]->value,arguments[0])) { found = i; break; }
                if (method == AssociationMethod::get) {
                    stack.push_back(found == target->items.size() ? values.zero(info.element,false,true) : values.copy(target->items[found+1]->value));
                } else if (found != target->items.size()) values.write(target->items[found+1],arguments[1]);
                else {
                    if (values.remaining < 2 || target->items.size() > target->items.max_size()-2) trap(instruction,RuntimeError::allocation_limit);
                    auto key = values.cell(info.key,values.copy(arguments[0]));
                    auto value = values.cell(info.element,values.copy(arguments[1]));
                    const auto next = target->items.size()+2;
                    if (next > target->items.capacity()) {
                        const auto capacity = target->items.capacity();
                        target->items.reserve(capacity <= target->items.max_size()/2 ? std::max(next,capacity*2) : next);
                    }
                    target->items.push_back(std::move(key)); target->items.push_back(std::move(value));
                }
            } else {
                std::u16string text;
                const auto size=target->items.size();
                for (std::size_t i=0;i<size;i+=2) {
                    append_collection_text(values,text,target->items[i]->value,instruction,options);
                    append_collection_text(values,text,target->items[i+1]->value,instruction,options);
                    // Original AssocArray uses CRLF, including on non-Windows hosts.
                    text.back() = u'\r';
                    if (text.size() == 1'048'576) trap(instruction,RuntimeError::string_limit);
                    text += u'\n';
                }
                if (method == AssociationMethod::to_string) stack.emplace_back(std::move(text));
                else write(text,instruction); // Println also adds no extra newline.
            }
            break;
        }
        case Op::buffer_call: {
            const auto method = static_cast<BufferMethod>(instruction.operand);
            const auto& info = type_info(program,instruction.type);
            const auto parameters = buffer_parameters(info.kind,info.element,method);
            std::vector<Value> arguments(parameters.size());
            for (std::size_t i=arguments.size();i>0;--i) arguments[i-1] = pop();
            if (method == BufferMethod::construct) {
                stack.emplace_back(values.buffer(instruction.type,std::get<std::int32_t>(arguments[0]))); break;
            }
            const auto target = std::get<std::shared_ptr<Aggregate>>(pop());
            if (target->nil) trap(instruction,RuntimeError::nil_reference);
            auto integer = [&](std::size_t i) { return std::get<std::int32_t>(arguments[i]); };
            auto find = [&]() {
                for (std::size_t i=0;i<target->count;++i) if (values.equal(target->items[i]->value,arguments[0])) return static_cast<std::int32_t>(i);
                return std::int32_t{-1};
            };
            auto index = [&]() {
                const auto i = integer(0);
                if (i < 0 || static_cast<std::size_t>(i) >= target->count) trap(instruction,RuntimeError::index_bounds);
                return static_cast<std::size_t>(i);
            };
            auto grow = [&]() {
                if (target->count >= INT32_MAX) trap(instruction,RuntimeError::integer_overflow);
                values.resize_buffer(target,static_cast<std::int32_t>(target->count)+1);
            };
            switch (method) {
            case BufferMethod::add:
                if (info.kind == CompoundKind::dynarray || find() == -1) { grow(); values.write(target->items[target->count-1],arguments[0]); }
                break;
            case BufferMethod::insert: {
                const auto pos = index(); grow();
                for (std::size_t i=target->count-1;i>pos;--i) values.write(target->items[i],target->items[i-1]->value);
                values.write(target->items[pos],arguments[1]); break;
            }
            case BufferMethod::remove: {
                const auto pos = info.kind == CompoundKind::simple_set ? find() : static_cast<std::int32_t>(index());
                if (pos >= 0) {
                    for (std::size_t i=static_cast<std::size_t>(pos);i+1<target->count;++i) values.write(target->items[i],target->items[i+1]->value);
                    --target->count;
                }
                break;
            }
            case BufferMethod::find: stack.emplace_back(find()); break;
            case BufferMethod::contains: stack.emplace_back(find() >= 0); break;
            case BufferMethod::reserve: values.reserve_buffer(target,integer(0)); break;
            case BufferMethod::resize: values.resize_buffer(target,integer(0)); break;
            case BufferMethod::count: stack.emplace_back(static_cast<std::int32_t>(target->count)); break;
            case BufferMethod::capacity: stack.emplace_back(static_cast<std::int32_t>(target->items.size())); break;
            case BufferMethod::get: stack.push_back(values.copy(target->items[index()]->value)); break;
            case BufferMethod::set: values.write(target->items[index()],arguments[1]); break;
            case BufferMethod::to_string: case BufferMethod::print: case BufferMethod::println: {
                std::u16string text;
                const auto size=target->count;
                for (std::size_t i=0;i<size;++i){
                    const auto item=target->items[i];
                    append_collection_text(values,text,item->value,instruction,options,false,item);
                }
                if (method == BufferMethod::to_string) stack.emplace_back(std::move(text));
                else { write(text,instruction); if (method == BufferMethod::println) write(u"\n",instruction); }
                break;
            }
            case BufferMethod::construct: break;
            }
            break;
        }
        case Op::endpoint_call: {
            const auto method = static_cast<EndpointMethod>(instruction.operand);
            std::optional<Value> argument;
            if (method == EndpointMethod::add) argument = pop();
            auto collection = std::get<std::shared_ptr<Aggregate>>(pop());
            if (collection->nil) trap(instruction,RuntimeError::nil_reference);
            auto& ends = *collection->ends;
            const bool lifo = type_info(program,instruction.type).kind == CompoundKind::stack;
            if (method == EndpointMethod::add) {
                values.append_endpoint(collection,*argument);
            } else if (method == EndpointMethod::is_empty) stack.emplace_back(!ends.head);
            else if (method == EndpointMethod::top || method == EndpointMethod::remove) {
                if (!ends.head) trap(instruction,lifo ? RuntimeError::stack_empty : RuntimeError::queue_empty);
                auto result=values.copy(ends.head->value);
                if (method == EndpointMethod::remove) {
                    ends.head=ends.head->next;
                    if (!ends.head) ends.tail.reset();
                }
                stack.push_back(std::move(result));
            } else {
                std::u16string text;
                // ToString may edit this collection. Read the current node's link after it returns.
                std::size_t rendered=0;
                for (auto node=ends.head;node;node=node->next) {
                    if ((rendered++&255U)==0 && options.cancelled && options.cancelled())
                        trap(instruction,RuntimeError::cancelled);
                    append_collection_text(values,text,node->value,instruction,options,!lifo);
                }
                if (method == EndpointMethod::to_string) stack.emplace_back(std::move(text));
                else {
                    write(text,instruction);
                    // Collections.Stack.Print also writes a newline in the original unit.
                    if (lifo || method == EndpointMethod::println) write(u"\n",instruction);
                }
            }
            break;
        }
        case Op::read_value: {
            auto value=console.read(instruction.type,instruction.location); account_number(value); stack.push_back(std::move(value)); break;
        }
        case Op::file_print: {
            const auto value=pop(); auto& file=text_file(stack.back(),instruction.location);
            text_write(file,output_scalar(value,instruction),instruction.location); break;
        }
        case Op::print_output: case Op::file_output: {
            std::vector<Value> arguments(instruction.operand/4);
            for (auto value=arguments.rbegin();value!=arguments.rend();++value) *value=pop();
            const bool file_output=instruction.op==Op::file_output;
            const auto receiver=file_output ? pop() : Value{std::int32_t{0}};
            const auto method=static_cast<TextOutput>(instruction.operand%4);
            auto* file=file_output ? &text_file(receiver,instruction.location) : nullptr;
            const auto emit_text=[&](std::u16string_view text) {
                if (file) text_write(*file,text,instruction.location); else write(text,instruction);
            };
            // Empty Write and Print do not require an assigned or open file.
            if (arguments.empty() && (method==TextOutput::write || method==TextOutput::print)) break;
            for (std::size_t n=0;n<arguments.size();++n) {
                emit_text(compound(value_type(arguments[n]))
                    ? output_object(arguments[n],value_type(arguments[n]),instruction) : output_scalar(arguments[n],instruction));
                if (method==TextOutput::print || (method==TextOutput::println && n+1<arguments.size())) {
                    const auto& delimiter=delimiter_value();
                    if (std::holds_alternative<NilString>(delimiter) || !string_text(delimiter).empty())
                        emit_text(output_scalar(delimiter,instruction));
                }
            }
            if (method==TextOutput::writeln || method==TextOutput::println) emit_text(file ? file_newline : u"\n");
            break;
        }
        case Op::file_read: {
            const auto target=std::get<std::shared_ptr<Cell>>(pop());
            auto& file=text_file(stack.back(),instruction.location);
            const auto value=short_string(instruction.type)
                ? Value{text_read_short_string(file,static_cast<std::int32_t>(short_string_capacity(instruction.type)),instruction.location)}
                : text_read(file,instruction.type,instruction.location);
            account_number(value); values.write(target,value); break;
        }
        case Op::file_newline:
            text_write(text_file(stack.back(),instruction.location),file_newline,instruction.location); break;
        case Op::file_skip_line: text_skip_line(text_file(stack.back(),instruction.location),instruction.location); break;
        case Op::increment: {
            if (instruction.type==Type::boolean) {
                const auto target=std::get<std::shared_ptr<Cell>>(pop()); values.write(target,!std::get<bool>(target->value)); break;
            }
            const auto step=pop(); auto target=std::get<std::shared_ptr<Cell>>(pop()); auto operation=instruction;
            operation.op=instruction.operand ? Op::subtract : Op::add;
            if(enumeration(program,instruction.type)) {const auto delta=std::int64_t(std::get<std::int32_t>(step));values.write(target,enum_advance(std::get<EnumValue>(target->value),instruction.operand ? -delta : delta,instruction.location));}
            else if (wide_unsigned(instruction.type)) values.write(target,shifted_unsigned(instruction.type,target->value,integral_number(step,instruction.location),instruction.operand!=0,instruction.location));
            else if (instruction.type==Type::integer) values.write(target,integer_operation(std::get<std::int32_t>(target->value),std::get<std::int32_t>(step),operation));
            else if (instruction.type==Type::int64) values.write(target,integer_operation(std::get<std::int64_t>(target->value),std::get<std::int64_t>(step),operation));
            else {
                const auto old=integral_number(target->value,instruction.location);
                const auto amount=std::int64_t(std::get<std::int32_t>(step));
                const auto next=instruction.operand ? old-amount : old+amount;
                const auto [minimum,maximum]=instruction.type==Type::character ? std::pair<std::int64_t,std::int64_t>{0,65535} : small_integer_bounds(instruction.type);
                if (next<minimum || next>maximum) trap(instruction,RuntimeError::integer_overflow);
                values.write(target,instruction.type==Type::character ? Value{static_cast<char16_t>(next)} : checked_small_integer(instruction.type,next,instruction.location));
            }
            break;
        }
        case Op::mutate_string: {
            const auto& signature=stdlib::signatures()[instruction.operand];
            const auto ref=stdlib::string_mutation_reference(signature.function).value();
            std::vector<Value> arguments(signature.parameters.size());
            const bool implicit_capacity=short_string(instruction.type) && signature.function!=stdlib::Function::delete_string;
            for (std::size_t i=arguments.size()-implicit_capacity;i>0;--i) arguments[i-1]=pop();
            auto target=std::get<std::shared_ptr<Cell>>(arguments[ref]); arguments[ref]=target->value;
            if (implicit_capacity)
                arguments.back()=static_cast<std::int32_t>(short_string_capacity(instruction.type));
            if(auto result=stdlib::mutate_text(signature.function,arguments,instruction.location,services,target))values.write(target,*result);
            break;
        }
        case Op::print_call: {
            const auto method=static_cast<PrintMethod>(instruction.operand&255U);const auto callback=method==PrintMethod::sequence_map_lines ? static_cast<Type>(instruction.operand>>8U) : Type::invalid;std::vector<Value> arguments(print_parameters(instruction.type,method,callback).size());for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();
            stack.push_back(print_invoke(values,instruction.type,method,callback,arguments,delimiter_value,[&]{return !program.print_matrix_format || std::get<bool>(globals[*program.print_matrix_format]->value);},[&](auto text){write(text,instruction);},options));break;
        }
        case Op::empty_call: {
            const auto method=static_cast<EmptyMethod>(instruction.operand);std::vector<Value> arguments(empty_parameters(program.types,method).size());for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();stack.push_back(empty_invoke(values,instruction.type,method,arguments,options));break;
        }
        case Op::new_set_call: {
            const auto method=static_cast<NewSetMethod>(instruction.operand&127U);const bool ref=(instruction.operand&128U)!=0;const auto parameters=new_set_parameters(program.types,instruction.type,method,ref);
            std::vector<Value> arguments(parameters.size());for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();auto result=new_set_invoke(values,instruction.type,method,ref,arguments,options);
            if(new_set_result(program.types,instruction.type,method)!=Type::unit)stack.push_back(std::move(result));break;
        }
        case Op::interface_cast: {auto value=pop();stack.push_back(interface_cast(values,instruction.type,static_cast<Type>(instruction.operand>>1U),(instruction.operand&1U)!=0,value));break;}
        case Op::interface_call: {
            const auto count=interface_contract(program.types,instruction.type).at(instruction.operand).parameters.size();
            const auto& target=std::get<std::shared_ptr<Aggregate>>(stack[stack.size()-count-1]);
            const bool builtin_comparable=nongeneric_comparable_type(type_info(program,instruction.type))
                && target && type_info(program,target->type).kind==CompoundKind::boxed_object;
            if(builtin_comparable || native_record_interface_target(program,instruction.type,stack[stack.size()-count-1])||native_collection_target(program,instruction.type,stack[stack.size()-count-1])){
                std::vector<Value> arguments(count);for(auto it=arguments.rbegin();it!=arguments.rend();++it)*it=pop();auto receiver=pop();auto result=interface_invoke(values,instruction.type,instruction.operand,receiver,arguments,options);if(interface_contract(program.types,instruction.type).at(instruction.operand).result!=Type::unit)stack.push_back(std::move(result));break;
            }
            const auto& receiver=std::get<std::shared_ptr<Aggregate>>(stack[stack.size()-count-1]);
            if(receiver && !receiver->nil && (type_info(program,receiver->type).kind==CompoundKind::comparer || type_info(program,receiver->type).kind==CompoundKind::equality_comparer)){
                std::vector<Value> arguments(count);for(auto it=arguments.rbegin();it!=arguments.rend();++it)*it=pop();auto object=pop();stack.emplace_back(type_info(program,std::get<std::shared_ptr<Aggregate>>(object)->type).kind==CompoundKind::equality_comparer ? equality_invoke(values,instruction.type,instruction.operand,object,arguments,options) : comparer_invoke(values,instruction.type,object,arguments,options));
            }else{const auto id=interface_target(values,instruction.type,instruction.operand,stack[stack.size()-count-1],options);enter_routine(id,instruction.location);}break;
        }
        case Op::comparer_create: {auto callback=instruction.operand ? pop() : Value{std::int32_t{0}};stack.emplace_back(type_info(program,instruction.type).kind==CompoundKind::equality_comparer ? equality_create(values,instruction.type,options) : comparer_create(values,instruction.type,instruction.operand ? &callback : nullptr,options));break;}
        case Op::enumerator_call: {
            const auto method=static_cast<EnumeratorMethod>(instruction.operand&255U);const auto payload=static_cast<Type>(instruction.operand>>8U);
            if(compound(instruction.type) && type_info(program,instruction.type).kind==CompoundKind::enumerator){const auto object=std::get<std::shared_ptr<Aggregate>>(stack.back());if(object && !object->nil && (type_info(program,object->type).kind==CompoundKind::object_class||(type_info(program,object->type).kind==CompoundKind::record&&type_info(program,object->type).native_record==NativeRecord::none))){const auto slot=method==EnumeratorMethod::move ? 0U : method==EnumeratorMethod::current ? 1U : method==EnumeratorMethod::dispose ? 2U : 3U;enter_routine(interface_target(values,instruction.type,slot,stack.back(),options),instruction.location);break;}}
            auto argument=pop();auto result=enumerator_invoke(values,instruction.type,payload,method,argument,options);if(enumerator_result(program,instruction.type,payload,method)!=Type::unit)stack.push_back(std::move(result));break;
        }
        case Op::dictionary_call: {
            const auto method=static_cast<DictionaryMethod>(instruction.operand&255U);const auto payload=static_cast<Type>(instruction.operand>>8U);const auto parameters=dictionary_parameters(program.types,instruction.type,payload,method);
            std::vector<Value> arguments(parameters.size());for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();auto result=dictionary_invoke(values,instruction.type,payload,method,arguments,options);
            if(dictionary_result(program.types,instruction.type,payload,method)!=Type::unit)stack.push_back(std::move(result));break;
        }
        case Op::hash_set_call: {
            const auto method=static_cast<HashSetMethod>(instruction.operand&255U);const auto sequence=static_cast<Type>(instruction.operand>>8U);const auto parameters=hash_set_parameters(program.types,instruction.type,sequence,method);
            std::vector<Value> arguments(parameters.size());for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();auto result=hash_set_invoke(values,instruction.type,sequence,method,arguments,options);
            if(hash_set_result(instruction.type,method,sequence)!=Type::unit)stack.push_back(std::move(result));break;
        }
        case Op::ordinal_range_call: {
            const auto method=static_cast<OrdinalRangeMethod>(instruction.operand);const auto parameters=ordinal_range_parameters(program.types,instruction.type,method);
            std::vector<Value> arguments(parameters.size());for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();
            auto result=ordinal_range_invoke(values,instruction.type,method,arguments,options);if(ordinal_range_result(program.types,instruction.type,method)!=Type::unit)stack.push_back(std::move(result));break;
        }
        case Op::sorted_set_call: {
            const auto method=static_cast<SortedSetMethod>(instruction.operand);
            std::vector<Value> arguments(sorted_set_parameters(program.types,instruction.type,method).size());
            for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();
            auto result=sorted_set_invoke(values,instruction.type,method,arguments,options);
            if(sorted_set_result(program.types,instruction.type,method)!=Type::unit)stack.push_back(std::move(result));
            break;
        }
        case Op::real_interval_call: {
            const auto method=static_cast<RealIntervalMethod>(instruction.operand);const auto parameters=real_interval_parameters(instruction.type,method);
            std::vector<Value> arguments(parameters.size());for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();stack.push_back(real_interval_invoke(values,instruction.type,method,arguments));break;
        }
        case Op::compound_call: {
            const auto method=static_cast<CompoundMethod>(instruction.operand);std::vector<Value> arguments(compound_parameters(program,instruction.type,method).size());
            for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();auto result=compound_invoke(values,instruction.type,method,arguments,options);
            if(compound_result(instruction.type,method)!=Type::unit)stack.push_back(std::move(result));break;
        }
        case Op::ini_call: {
            const auto method=static_cast<IniMethod>(instruction.operand);std::vector<Value> arguments(ini_parameters(instruction.type,method).size());
            for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();
            auto result=ini_invoke(values,files,instruction.type,method,arguments,options);
            if(method==IniMethod::construct && class_parent(program.types,instruction.type)!=Type::invalid)
                initialize_class_fields(values,result);
            if(method==IniMethod::initialize)
                initialize_class_fields(values,arguments.front(),instruction.type,class_parent(program.types,frame.routine->owner));
            if(ini_result(instruction.type,method)!=Type::unit)stack.push_back(std::move(result));break;
        }
        case Op::pointer_call: {
            const auto method=static_cast<PointerMethod>(instruction.operand);
            if (method==PointerMethod::allocate || method==PointerMethod::release) {
                auto target=std::get<std::shared_ptr<Cell>>(pop());
                if (method==PointerMethod::allocate) {
                    if (!values.remaining) trap(instruction,RuntimeError::allocation_limit);
                    --values.remaining;
                    const auto pointee=type_info(program,instruction.type).element;
                    auto fresh=std::get<std::shared_ptr<Aggregate>>(values.zero(instruction.type,true));
                    auto initial=initialized_default(values,pointee,false,false,record_initializer_operand(program,pointee));
                    fresh->items.push_back(values.cell(pointee,std::move(initial)));
                    values.write(target,fresh);
                } else {
                    auto previous=std::get<std::shared_ptr<Aggregate>>(target->value);
                    previous->items.clear();
                    values.write(target,values.zero(instruction.type));
                }
                break;
            }
            const auto pointer=std::get<std::shared_ptr<Aggregate>>(pop());
            if (pointer->nil) trap(instruction,RuntimeError::nil_reference);
            if (pointer->items.empty())
                throw Error("E_NIL",instruction.location,"Cannot dereference a disposed pointer","Нельзя разыменовать освобождённый указатель");
            const auto& target=pointer->items.front();
            if (method==PointerMethod::load) stack.push_back(values.copy(target->value));
            else stack.push_back(target);
            break;
        }
        case Op::object_cast: {
            auto payload=static_cast<Type>(instruction.operand>>1U);
            auto value=pop();
            if (instruction.operand&1U) {
                const auto& object=std::get<std::shared_ptr<Aggregate>>(value);
                const bool class_reference=valid_class_ancestry(program.types,payload);
                if (object->nil) {
                    if (!class_reference && !native_object_reference_payload(program.types,payload) && payload!=Type::string && payload!=Type::type_descriptor
                        && (!compound(payload) || type_info(program,payload).kind!=CompoundKind::array))
                        trap(instruction,RuntimeError::nil_reference);
                    stack.push_back(values.zero(payload,false,true));
                    break;
                }
                const auto item=object->items.empty() ? std::shared_ptr<Cell>{} : object->items.front();
                if(item && enumeration(program,payload) && (item->type==Type::integer || enumeration(program,item->type))){
                    const auto number=item->type==Type::integer ? std::get<std::int32_t>(item->value) : std::get<EnumValue>(item->value).value;
                    stack.push_back(EnumValue{payload,number});break;
                }
                if (!item || (item->type!=payload
                    && (!class_reference || !class_reference_compatible(program.types,item->type,payload))))
                    throw Error("E_CAST",instruction.location,"Object cannot be converted to the requested type",
                        "Нельзя привести object к запрошенному типу");
                stack.push_back(typed_value_copy(values,payload,item->value));
            } else {
                if(object_user_interface_payload(program.types,payload)){
                    const auto& target=std::get<std::shared_ptr<Aggregate>>(value);
                    if(target && !target->nil){
                        if(type_info(program,target->type).kind==CompoundKind::boxed_object){stack.push_back(std::move(value));break;}
                        payload=target->type;
                    }
                }
                stack.push_back(values.box_value(instruction.type,payload,std::move(value)));
            }
            break;
        }
        case Op::comparable_call: {
            const auto method=static_cast<ComparableMethod>(instruction.operand);std::vector<Value> arguments(comparable_parameters(instruction.type,method).size());
            for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();
            stack.emplace_back(comparable_invoke(values,instruction.type,method,arguments,options));break;
        }
        case Op::enum_call: {
            const auto method=static_cast<EnumMethod>(instruction.operand&255U);const auto other=method==EnumMethod::has_flag ? static_cast<Type>(instruction.operand>>8U) : Type::invalid;
            std::vector<Value> arguments(enum_parameters(instruction.type,method,other).size());
            for(std::size_t i=arguments.size();i>0;--i)arguments[i-1]=pop();
            stack.emplace_back(enum_invoke(program,instruction.type,method,arguments,instruction.location));break;
        }
        case Op::for_step_check:
            if(!std::get<std::int32_t>(pop()))throw runtime_error(RuntimeError::for_step_zero,instruction.location);break;
        case Op::text_lines:
            stack.emplace_back(text_lines_sequence(values,instruction.type,pop()));break;
        case Op::directory_sequence: {
            const auto pattern=pop(),path=pop();stack.emplace_back(directory_sequence_create(values,files,instruction.type,static_cast<DirectorySequenceMethod>(instruction.operand),path,pattern,options));break;
        }
        case Op::read_lines: {
            const auto encoding=instruction.operand ? std::optional<Value>{pop()} : std::nullopt;const auto path=pop();
            stack.emplace_back(file_read_lines(values,files,instruction.type,path,encoding ? &*encoding : nullptr,options));break;
        }
        case Op::write_lines: {
            const auto encoding=instruction.operand ? std::optional<Value>{pop()} : std::nullopt;
            const auto source=std::get<std::shared_ptr<Aggregate>>(pop());const auto path=pop();
            file_write_lines(values,files,path,source,encoding ? &*encoding : nullptr,options);break;
        }
        case Op::array_copy: {
            const auto original=std::get<std::shared_ptr<Aggregate>>(pop());
            const bool list=type_info(program,instruction.type).kind==CompoundKind::list;
            if (original->nil) { if (!list) trap(instruction,RuntimeError::nil_reference);stack.emplace_back(original);break; }
            auto result=values.array(instruction.type,original->items.size(),true);
            result->rows=original->rows;result->columns=original->columns;
            for (std::size_t i=0;i<result->items.size();++i) {
                if (i>=options.instruction_limit) trap(instruction,RuntimeError::instruction_limit);
                if ((i&255U)==0 && options.cancelled && options.cancelled()) trap(instruction,RuntimeError::cancelled);
                values.write(result->items[i],original->items[i]->value);
                if (list) values.own_list_cell(result->items[i],result);
            }
            stack.emplace_back(result); break;
        }
        case Op::array_high: {
            auto array=std::get<std::shared_ptr<Aggregate>>(pop());
            stack.emplace_back(static_cast<std::int32_t>(type_info(program,instruction.type).rank==2 ? array->rows : array->items.size())-1); break;
        }
        case Op::sort_call: {
            const bool has_callback=sort_callback(instruction.operand)!=Type::invalid;auto callback=has_callback ? pop() : Value{std::int32_t{0}};
            const bool range=(instruction.operand&sort_range)!=0;const auto count=range ? std::get<std::int32_t>(pop()) : -1,index=range ? std::get<std::int32_t>(pop()) : 0;
            auto items=sort_paired(instruction.operand) ? pop() : Value{std::int32_t{0}};auto array=pop();sort_array(values,instruction.type,instruction.operand,array,has_callback ? &callback : nullptr,options,index,count,sort_paired(instruction.operand) ? &items : nullptr);break;
        }
        case Op::sequence_sort: {
            auto source=pop();const auto code=(type_info(program,instruction.type).element==Type::string ? static_cast<unsigned>(SortMethod::ordinal_order) : 0U)|(instruction.operand ? sort_descending : 0U);sort_array(values,instruction.type,code,source,nullptr,options);break;
        }
        case Op::sequence_fill: {
            const auto value=pop(); auto sequence=std::get<std::shared_ptr<Aggregate>>(pop());
            if (sequence->nil) trap(instruction,RuntimeError::nil_reference);
            for (const auto& item:sequence->items) values.write(item,value); break;
        }
        case Op::make_default: {
            const bool constructed=(instruction.operand&3U)==1;
            auto value=initialized_default(values,instruction.type,constructed,(instruction.operand&3U)==2,instruction.operand>>2U);
            if(constructed && compound(instruction.type) && type_info(program,instruction.type).kind==CompoundKind::object_class)
                initialize_class_fields(values,value);
            stack.push_back(std::move(value));
            break;
        }
        case Op::load_global: stack.push_back(typed_value_copy(values,instruction.type,globals[instruction.operand]->value)); break;
        case Op::store_global: values.write(globals[instruction.operand],pop()); break;
        case Op::ref_local: stack.emplace_back(locals[instruction.operand]); break;
        case Op::ref_global: stack.emplace_back(globals[instruction.operand]); break;
        case Op::store_ref: {
            auto value = pop(); auto target = std::get<std::shared_ptr<Cell>>(pop()); values.write(target,value); break;
        }
        case Op::drop: (void)pop(); break;
        case Op::store_index: {
            const auto value=pop();const auto last=std::int64_t(std::get<std::int32_t>(pop()));
            const bool matrix=type_info(program,instruction.type).rank==2;const auto first=matrix ? std::int64_t(std::get<std::int32_t>(pop())) : last;
            const auto array=std::get<std::shared_ptr<Aggregate>>(pop());if(!array || array->nil)trap(instruction,RuntimeError::nil_reference);
            if(first<0 || last<0 || (matrix && (static_cast<std::uint64_t>(first)>=array->rows || static_cast<std::uint64_t>(last)>=array->columns)))trap(instruction,type_info(program,instruction.type).kind==CompoundKind::list ? RuntimeError::list_index : RuntimeError::index_bounds);
            const auto index=matrix ? static_cast<std::uint64_t>(first)*array->columns+static_cast<std::uint64_t>(last) : static_cast<std::uint64_t>(first);
            if(index>=array->items.size())trap(instruction,type_info(program,instruction.type).kind==CompoundKind::list ? RuntimeError::list_index : RuntimeError::index_bounds);values.write(array->items[static_cast<std::size_t>(index)],value);break;
        }
        case Op::store_field: {
            const auto value=pop();const auto object=std::get<std::shared_ptr<Aggregate>>(pop());if(!object || object->nil)trap(instruction,RuntimeError::nil_reference);values.write(object->items[instruction.operand],value);break;
        }
        case Op::get_index: case Op::ref_index: {
            if (compound(instruction.type) && type_info(program,instruction.type).kind==CompoundKind::sequence) {
                const auto index=std::get<std::int64_t>(pop()); const auto sequence=std::get<std::shared_ptr<Aggregate>>(pop());
                stack.push_back(sequence_at(values,sequence,index,options)); break;
            }
            const auto position=std::get<std::int32_t>(pop());
            const auto last=std::int64_t(position);
            const bool matrix=!string_type(instruction.type) && type_info(program,instruction.type).rank==2 && !instruction.operand;
            const auto first=matrix ? std::int64_t(std::get<std::int32_t>(pop())) : last;
            const auto value=pop();
            if (short_string(instruction.type)) {
                const std::array<Value,3> args{value,position,static_cast<std::int32_t>(short_string_capacity(instruction.type))};
                stack.push_back(*stdlib::invoke_text(stdlib::Function::get_short_string_char,args,instruction.location));
                break;
            }
            if (instruction.type==Type::string) {
                if (std::holds_alternative<NilString>(value)) trap(instruction,RuntimeError::nil_reference);
                const auto& text=string_text(value); const auto offset=first-(instruction.operand ? 0 : 1);
                if (offset<0 || static_cast<std::size_t>(offset)>=text.size()) trap(instruction,RuntimeError::index_bounds);
                stack.emplace_back(text[static_cast<std::size_t>(offset)]); break;
            }
            auto array = std::get<std::shared_ptr<Aggregate>>(value);
            if (array->nil) trap(instruction,RuntimeError::nil_reference);
            std::int64_t index=first;
            if (matrix) {
                if (first<0 || last<0 || static_cast<std::uint64_t>(first)>=array->rows || static_cast<std::uint64_t>(last)>=array->columns)
                    trap(instruction,RuntimeError::index_bounds);
                index=static_cast<std::int64_t>(static_cast<std::size_t>(first)*array->columns+static_cast<std::size_t>(last));
            }
            if (index < 0 || static_cast<std::size_t>(index) >= array->items.size()) trap(instruction,type_info(program,instruction.type).kind==CompoundKind::list ? RuntimeError::list_index : RuntimeError::index_bounds);
            auto cell = array->items[static_cast<std::size_t>(index)];
            if (instruction.op == Op::ref_index) stack.emplace_back(cell); else stack.push_back(values.copy(cell->value));
            break;
        }
        case Op::get_field: {
            auto record = std::get<std::shared_ptr<Aggregate>>(pop());
            if (record->nil) trap(instruction,RuntimeError::nil_reference);
            stack.push_back(values.copy(record->items[instruction.operand]->value)); break;
        }
        case Op::ref_field: {
            const auto receiver=pop();
            auto record=type_info(program,instruction.type).kind==CompoundKind::object_class
                ? std::get<std::shared_ptr<Aggregate>>(receiver) : std::get<std::shared_ptr<Aggregate>>(std::get<std::shared_ptr<Cell>>(receiver)->value);
            if (!record || record->nil) trap(instruction,RuntimeError::nil_reference);
            stack.emplace_back(descendant_reference(receiver,record->items[instruction.operand])); break;
        }
        case Op::length: {
            const auto value=pop();
            if (compound(instruction.type) && type_info(program,instruction.type).kind==CompoundKind::sequence) {
                stack.emplace_back(static_cast<std::int64_t>(sequence_length(std::get<std::shared_ptr<Aggregate>>(value),instruction.location))); break;
            }
            if (string_type(instruction.type)) { stack.emplace_back(static_cast<std::int32_t>(string_text(value).size())); break; }
            auto array = std::get<std::shared_ptr<Aggregate>>(value);
            if (array->nil && (instruction.operand || type_info(program,instruction.type).kind==CompoundKind::list)) trap(instruction,RuntimeError::nil_reference);
            stack.emplace_back(static_cast<std::int32_t>(array->items.size())); break;
        }
        case Op::array_new: case Op::array_literal: {
            if (type_info(program,instruction.type).rank==2) {
                const auto columns=std::get<std::int32_t>(pop()), rows=std::get<std::int32_t>(pop());
                auto array=values.matrix(instruction.type,rows,columns);initialize_record_array(values,array,instruction.operand);stack.emplace_back(std::move(array)); break;
            }
            const auto count = instruction.op == Op::array_literal ? static_cast<std::int32_t>(instruction.operand) : std::get<std::int32_t>(pop());
            if (count < 0) trap(instruction,RuntimeError::array_length);
            auto array = values.array(instruction.type,static_cast<std::size_t>(count),instruction.op==Op::array_new&&instruction.operand==raw_array_initializer);
            if (instruction.op == Op::array_literal)
                for (auto n = array->items.size(); n > 0; --n) values.write(array->items[n-1],pop());
            else if(instruction.operand!=raw_array_initializer)initialize_record_array(values,array,instruction.operand);
            stack.emplace_back(array); break;
        }
        case Op::resize_array: {
            if (type_info(program,instruction.type).rank==2) {
                const auto columns=std::get<std::int32_t>(pop()), rows=std::get<std::int32_t>(pop());
                const auto original=std::get<std::shared_ptr<Aggregate>>(pop());
                const auto target=std::get<std::shared_ptr<Cell>>(pop());
                auto result=values.matrix(instruction.type,rows,columns);
                // Source SetLength on a matrix constructs/initializes the complete
                // destination before CopyWithSize and assignment of the target.
                initialize_record_array(values,result,instruction.operand);
                std::size_t copied=0;
                for (std::size_t r=0;r<std::min(result->rows,original->rows);++r)
                    for (std::size_t c=0;c<std::min(result->columns,original->columns);++c) {
                        if ((copied++&255U)==0 && options.cancelled && options.cancelled()) trap(instruction,RuntimeError::cancelled);
                        values.write(result->items[r*result->columns+c],original->items[r*original->columns+c]->value);
                    }
                values.write(target,result); break;
            }
            const auto count = std::get<std::int32_t>(pop()); auto target = std::get<std::shared_ptr<Cell>>(pop());
            if (count < 0) trap(instruction,RuntimeError::array_length);
            const auto original = std::get<std::shared_ptr<Aggregate>>(target->value);
            if (static_cast<std::size_t>(count) == original->items.size() && !original->nil) break;
            auto result = values.array(instruction.type,static_cast<std::size_t>(count));
            for (std::size_t i = 0; i < std::min(result->items.size(),original->items.size()); ++i) values.write(result->items[i],original->items[i]->value);
            values.write(target,result);initialize_record_array(values,result,instruction.operand,original->items.size()); break;
        }
        case Op::list_add: {
            auto value = pop(); auto list = std::get<std::shared_ptr<Aggregate>>(pop());
            if (list->nil) trap(instruction,RuntimeError::nil_reference);
            values.grow_list(list,list->items.size()+1);
            auto item=values.cell(type_info(program,instruction.type).element,values.copy(value)); values.own_list_cell(item,list);
            values.list_append_cell(list,std::move(item)); ++list->version; break;
        }
        case Op::list_clear: {
            auto list=std::get<std::shared_ptr<Aggregate>>(pop()); if (list->nil) trap(instruction,RuntimeError::nil_reference);
            values.list_erase(list,0,list->items.size()); ++list->version; break;
        }
        case Op::list_remove: {
            const auto index = std::get<std::int32_t>(pop()); auto list = std::get<std::shared_ptr<Aggregate>>(pop());
            if (list->nil) trap(instruction,RuntimeError::nil_reference);
            if (index < 0 || static_cast<std::size_t>(index) >= list->items.size()) trap(instruction,RuntimeError::list_index);
            values.list_erase(list,static_cast<std::size_t>(index),1); ++list->version; break;
        }
        case Op::list_contains: {
            auto value = pop(); auto list = std::get<std::shared_ptr<Aggregate>>(pop());
            stack.emplace_back(list_contains(values,list,value,options)); break;
        }
        case Op::fresh_local: {
            const auto value=values.copy(pop()); const auto cell=values.cell(instruction.type,value);
            locals[instruction.operand]=cell;
            if (program.locals[instruction.operand].global) globals[instruction.operand]=cell;
            break;
        }
        case Op::require_method_target: {
            const bool missing=instruction.type==Type::type_descriptor ? std::get<ReflectedType>(stack.back()).target==Type::invalid
                : instruction.type==Type::string ? std::holds_alternative<NilString>(stack.back())
                : instruction.type==Type::text_file ? !std::get<std::shared_ptr<TextFile>>(stack.back())
                : !std::get<std::shared_ptr<Aggregate>>(stack.back()) || std::get<std::shared_ptr<Aggregate>>(stack.back())->nil;
            if(missing){
                if(instruction.operand==1)throw runtime_error(RuntimeError::nil_reference,instruction.location);
                throw Error("E_ARGUMENT",instruction.location,"An instance method delegate requires an object target",
                    "Для делегата метода экземпляра требуется объект");
            }
            break;
        }
        case Op::routine_value: {
            const auto& captured=program.routines[instruction.operand].captures;
            if (captured.size()>=values.remaining) trap(instruction,RuntimeError::allocation_limit);
            values.remaining-=captured.size()+1;
            auto value=std::make_shared<Aggregate>(); value->type=instruction.type; value->routine=instruction.operand;
            for (auto index:captured) {
                // Non-null routine slots hold owned or inherited cells, including captured main-block cells.
                value->captures.push_back(frame.routine && locals[index] ? locals[index] : globals[index]);
            }
            if (!captured.empty()) closures.entries.push_back({value,{}});
            stack.emplace_back(std::move(value)); break;
        }
        case Op::call_value: {
            const auto count=type_info(program,instruction.type).parameters.size();
            const auto position=stack.size()-count-1;
            const auto callable=std::get<std::shared_ptr<Aggregate>>(stack[position]);
            stack.erase(stack.begin()+static_cast<std::ptrdiff_t>(position));
            enter_routine(values.callable_target(callable),instruction.location,callable->captures); break;
        }
        case Op::construct_user: {
            const auto count=program.routines[instruction.operand].parameters.size()-1;
            auto self=initialized_default(values,instruction.type,true,false,0);
            stack.insert(stack.end()-static_cast<std::ptrdiff_t>(count),std::move(self));
            enter_routine(instruction.operand,instruction.location);break;
        }
        case Op::call_user: enter_routine(instruction.operand,instruction.location); break;
        case Op::call_virtual: {
            const auto& signature=program.routines[instruction.operand];
            const auto& object=std::get<std::shared_ptr<Aggregate>>(stack[stack.size()-signature.parameters.size()]);
            if(!object || object->nil)trap(instruction,RuntimeError::nil_reference);
            const auto target=virtual_method_target(program,instruction.operand,object->type,instruction.location);
            enter_routine(target,instruction.location);
            break;
        }
        case Op::call_base_constructor:
            enter_routine(instruction.operand,instruction.location,{},class_parent(program.types,frame.routine->owner));
            break;
        case Op::initialize_base_fields: {
            const auto instance=pop();
            const auto parent=class_parent(program.types,instruction.type);
            if(parent!=Type::invalid)initialize_class_fields(values,instance,Type::invalid,parent);
            break;
        }
        case Op::return_user: {
            std::optional<Value> result;
            const auto constructor_owner=frame.routine->constructor ? frame.routine->owner : Type::invalid;
            const auto base_constructor_start=frame.base_constructor_start;
            if (constructor_owner!=Type::invalid)result=frame.locals[frame.routine->parameters.front().local]->value;
            else if (frame.routine->result != Type::unit) result = values.copy(frame.locals[frame.routine->result_local]->value);
            while(!frame.cursors.empty()){auto cursor=std::move(frame.cursors.back());frame.cursors.pop_back();sequence_dispose(values,cursor,options);}
            stack.resize(frame.base); frames.pop_back();
            if(result){
                if(constructor_owner!=Type::invalid)
                    initialize_class_fields(values,*result,constructor_owner,base_constructor_start);
                if(base_constructor_start==Type::invalid)stack.push_back(std::move(*result));
            }
            break;
        }
        case Op::call_builtin: {
            const auto count = stdlib::signatures()[instruction.operand].parameters.size();
            const auto start = stack.size() - count;
            auto value = stdlib::invoke(instruction.operand, std::span<const Value>(stack).subspan(start), instruction.location,services);
            account_number(value,std::span<const Value>(stack).subspan(start));
            stack.resize(start);
            if (instruction.type != Type::unit) stack.push_back(std::move(value));
            break;
        }
        case Op::push: stack.push_back(values.copy(program.constants[instruction.operand])); break;
        case Op::load: stack.push_back(typed_value_copy(values,instruction.type,locals[instruction.operand]->value)); break;
        case Op::store: values.write(locals[instruction.operand],pop()); break;
        case Op::convert: {
            const auto value = pop();
            if (short_string(instruction.type)) {
                if (const auto* ch=std::get_if<char16_t>(&value)) stack.emplace_back(std::u16string(1,*ch));
                else stack.emplace_back(string_text(value).substr(0,short_string_capacity(instruction.type)));
            }
            else if(instruction.type==Type::single){stack.emplace_back(single_number(value,instruction.location));}
            else if(value_type(value)==Type::single && instruction.type==Type::real){stack.emplace_back(static_cast<double>(std::get<float>(value)));}
            else if (instruction.type==Type::big_integer && value_type(value)!=instruction.type) {
                auto result=big_cast(value,instruction.type,instruction.location); account_number(result,std::span<const Value>(&value,1)); stack.push_back(std::move(result));
            } else if (value_type(value) == instruction.type) stack.push_back(value);
            else if (instruction.type==Type::string) stack.emplace_back(std::u16string(1,std::get<char16_t>(value)));
            else if (wide_unsigned(instruction.type)) stack.push_back(checked_unsigned_integer(instruction.type,value,instruction.location));
            else if (wide_unsigned(value_type(value))) {
                if (instruction.type==Type::real) stack.emplace_back(static_cast<double>(unsigned_number(value,instruction.location)));
                else stack.push_back(checked_signed_integer(instruction.type,value,instruction.location));
            }
            else if (small_integer(value_type(value))) {
                const auto n=integral_number(value,instruction.location);
                if (instruction.type==Type::integer) stack.emplace_back(std::int32_t(n));
                else if (instruction.type==Type::int64) stack.emplace_back(std::int64_t(n));
                else if (small_integer(instruction.type)) stack.push_back(checked_small_integer(instruction.type,n,instruction.location));
                else stack.emplace_back(double(n));
            }
            else if (instruction.type == Type::int64) stack.emplace_back(static_cast<std::int64_t>(std::get<std::int32_t>(value)));
            else if (instruction.type == Type::real) {
                if (value_type(value) == Type::integer) stack.emplace_back(static_cast<double>(std::get<std::int32_t>(value)));
                else if (value_type(value) == Type::int64) stack.emplace_back(static_cast<double>(std::get<std::int64_t>(value)));
                else stack.push_back(value);
            } else stack.push_back(value);
            break;
        }
        case Op::negate: {
            auto value = pop();
            if (instruction.type==Type::big_integer) {
                Value result=big_unary(instruction.op,std::get<BigInteger>(value),instruction.location,options);
                account_number(result,std::span<const Value>(&value,1)); stack.push_back(std::move(result));
            } else if(instruction.type==Type::single)stack.emplace_back(-std::get<float>(value));
            else if (instruction.type == Type::integer) {
                const auto n = std::get<std::int32_t>(value);
                if (n == std::numeric_limits<std::int32_t>::min()) trap(instruction, RuntimeError::integer_overflow);
                stack.emplace_back(-n);
            } else if (instruction.type == Type::int64) {
                const auto n = std::get<std::int64_t>(value);
                if (n == std::numeric_limits<std::int64_t>::min()) trap(instruction, RuntimeError::integer_overflow);
                stack.emplace_back(-n);
            } else if (instruction.type==Type::uint64) {
                const auto n=std::get<std::uint64_t>(value);
                if (n) trap(instruction,RuntimeError::integer_overflow);
                stack.emplace_back(std::uint64_t{0});
            } else stack.emplace_back(-std::get<double>(value));
            break;
        }
        case Op::logical_not: stack.emplace_back(!std::get<bool>(pop())); break;
        case Op::add: case Op::subtract: case Op::multiply:
        case Op::divide_real: case Op::divide_int: case Op::modulo: {
            auto right = pop(), left = pop();
            if (instruction.type==Type::big_integer) {
                Value result=big_binary(instruction.op,std::get<BigInteger>(left),std::get<BigInteger>(right),instruction.location,options);
                const std::array<Value,2> inputs{left,right}; account_number(result,inputs); stack.push_back(std::move(result));
            } else if(instruction.type==Type::single)stack.emplace_back(single_binary(instruction.op,std::get<float>(left),std::get<float>(right),instruction.location));
            else if (instruction.type == Type::integer) stack.emplace_back(integer_operation(
                std::get<std::int32_t>(left), std::get<std::int32_t>(right), instruction));
            else if (instruction.type == Type::int64) stack.emplace_back(integer_operation(
                std::get<std::int64_t>(left), std::get<std::int64_t>(right), instruction));
            else if (instruction.type==Type::uint64) stack.emplace_back(unsigned_operation(
                std::get<std::uint64_t>(left),std::get<std::uint64_t>(right),instruction));
            else if (instruction.type == Type::string) {
                constexpr std::size_t string_limit = 1'048'576;
                auto a = string_text(left);
                const auto& b = string_text(right);
                if (b.size() > string_limit || a.size() > string_limit - b.size())
                    trap(instruction, RuntimeError::string_limit);
                a += b;
                stack.emplace_back(std::move(a));
            } else {
                const auto a = std::get<double>(left), b = std::get<double>(right);
                double result = 0;
                switch (instruction.op) {
                case Op::add: result = a + b; break;
                case Op::subtract: result = a - b; break;
                case Op::multiply: result = a * b; break;
                default:
                    if (b == 0) trap(instruction, RuntimeError::division_zero);
                    result = a / b;
                }
                if (!std::isfinite(result)) trap(instruction, RuntimeError::real_overflow);
                stack.emplace_back(result);
            }
            break;
        }
        case Op::equal: case Op::not_equal: case Op::less: case Op::less_equal: case Op::greater: case Op::greater_equal: {
            const auto right = pop(), left = pop();
            bool result = false;
            if (instruction.type==Type::string) {
                const auto order=compare_strings(left,right);
                switch (instruction.op) {
                case Op::equal: result=order==0; break;
                case Op::not_equal: result=order!=0; break;
                case Op::less: result=order<0; break;
                case Op::less_equal: result=order<=0; break;
                case Op::greater: result=order>0; break;
                default: result=order>=0;
                }
                stack.emplace_back(result); break;
            }
            switch (instruction.op) {
            case Op::equal: result = values.equal(left,right); break;
            case Op::not_equal: result = !values.equal(left,right); break;
            case Op::less: result = left < right; break;
            case Op::less_equal: result = left <= right; break;
            case Op::greater: result = left > right; break;
            default: result = left >= right;
            }
            stack.emplace_back(result);
            break;
        }
        case Op::jump: frame.pc = instruction.operand; break;
        case Op::jump_false: if (!std::get<bool>(pop())) frame.pc = instruction.operand; break;
        case Op::print: write(output_scalar(pop(), instruction), instruction); break;
        case Op::newline: write(u"\n", instruction); break;
        case Op::read_line: {
            const auto value=console.read(instruction.type,instruction.location); account_number(value);
            values.write((program.locals[instruction.operand].global ? globals : locals)[instruction.operand],value); console.skip_line(instruction.location); break;
        }
        case Op::halt:
            while(!frame.cursors.empty()){auto cursor=std::move(frame.cursors.back());frame.cursors.pop_back();sequence_dispose(values,cursor,options);}
            frames.clear();break;
        }
    }
    }catch(const ProgramTermination&){throw;}catch(...){
        auto failure=std::current_exception();
        while(frames.size()>depth){
            auto failed=std::move(frames.back());frames.pop_back();if(stack.size()>failed.base)stack.resize(failed.base);
            for(auto it=failed.cursors.rbegin();it!=failed.cursors.rend();++it)try{sequence_finish(values,*it,options,failure);}catch(...){failure=std::current_exception();}
        }
        std::rethrow_exception(failure);
    }
    };
    std::int32_t exit_code=0;
    try { run_to(0); }
    catch(const ProgramTermination& request) { exit_code=request.code; }
    console_output.finish();
    if (constant_result) *constant_result=globals[0]->value;
    return exit_code;
}

std::int32_t execute(const Program& program, std::istream& input, std::ostream& output, const ExecutionOptions& options) {
    return execute_impl(program,input,output,options,nullptr);
}

Value execute_scalar_constant(const Program& program) {
    if (!program.routines.empty() || program.locals.size()!=1 || !program.locals[0].global
        || (compound(program.locals[0].type) && !enumeration(program,program.locals[0].type)) || program.locals[0].type==Type::text_file)
        throw Error("E_HIR",{},"Invalid scalar constant program");
    std::istringstream input; std::ostringstream output; Value result;
    ExecutionOptions options; options.instruction_limit=100'000; options.allocation_limit=1'048'576;
    execute_impl(program,input,output,options,&result);
    return result;
}

} // namespace abc
