#pragma once
#include "abc/big_integer.hpp"

#include <cstdint>
#include <array>
#include <cstddef>
#include <compare>
#include <functional>
#include <memory>
#include <deque>
#include <istream>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <utility>
#include <vector>

namespace abc {

struct SourceLocation {
    std::size_t offset = 0;
    std::size_t line = 1;
    std::size_t column = 1;
};

class Error : public std::runtime_error {
public:
    Error(std::string code, SourceLocation location, std::string message, std::string russian = {});
    std::string code;
    SourceLocation location;
    std::string russian;
};

// English remains available through what(); source and runtime errors carry Russian.
std::string format_diagnostic(const Error& error, std::string_view filename);

enum class Type { integer, int64, real, boolean, string, invalid, unit, nil, text_file, character, word, byte, shortint, smallint, longword, uint64, big_integer, type_descriptor, single, first_compound = 64, short_string_base = 4096 };
inline constexpr unsigned max_short_string_capacity=255;
inline constexpr Type short_string_type(unsigned capacity) { return static_cast<Type>(static_cast<unsigned>(Type::short_string_base)+capacity); }
inline constexpr bool short_string(Type t) { return t>Type::short_string_base && t<=short_string_type(max_short_string_capacity); }
inline constexpr unsigned short_string_capacity(Type t) { return static_cast<unsigned>(t)-static_cast<unsigned>(Type::short_string_base); }
inline bool string_type(Type t) { return t==Type::string || short_string(t); }
inline bool small_integer(Type t) { return t==Type::word || t==Type::byte || t==Type::shortint || t==Type::smallint; }
inline bool wide_unsigned(Type t) { return t==Type::longword || t==Type::uint64; }
inline bool integer_type(Type t) { return t==Type::integer || t==Type::int64 || small_integer(t) || wide_unsigned(t); }
inline bool ordinal(Type t) { return integer_type(t) || t==Type::character || t==Type::boolean; }
inline Type increment_step_type(Type t) { return t==Type::boolean ? Type::unit : t==Type::int64 || t==Type::uint64 ? Type::int64 : Type::integer; }
inline bool scalar(Type t) { return integer_type(t) || t==Type::big_integer || t==Type::real || t==Type::single || t==Type::boolean || string_type(t) || t==Type::character; }
inline std::pair<std::int64_t,std::int64_t> small_integer_bounds(Type t) {
    switch (t) {
    case Type::byte: return {0,255};
    case Type::shortint: return {-128,127};
    case Type::smallint: return {-32768,32767};
    case Type::word: return {0,65535};
    default: throw std::logic_error("Small integer type required");
    }
}
inline bool compound(Type t) { return t>=Type::first_compound && t<Type::short_string_base; }
inline Type reference_type(Type t) { return static_cast<Type>(static_cast<unsigned>(t) | 0x40000000U); }
std::string_view type_name(Type type);
std::optional<Type> find_type(std::string_view name);
bool numeric(Type type);
bool can_widen(Type from, Type to);

// Runtime representation is independent of the host's int, long and wchar_t.
struct Aggregate;
struct Cell;
struct TextFile;
struct TextEncoding;
struct IniState;
struct StringBuilderState;
struct NumberFormatState;
struct BinaryFile;
struct HashSetState;
struct SortedSetViewState;
struct HashSetCursor;
struct LinkedLinks { std::weak_ptr<Aggregate> prev, next; };
// A null string keeps its static string type and differs from an empty string.
struct NilString { auto operator<=>(const NilString&) const = default; };
struct NewSetValue {Type type=Type::invalid;std::shared_ptr<Cell> storage;bool operator==(const NewSetValue& other) const;std::strong_ordering operator<=>(const NewSetValue& other) const;};
struct EnumValue {Type type=Type::invalid;std::int32_t value=0;auto operator<=>(const EnumValue&) const=default;};
// A closed type-universe handle; implementation tags identify native runtime classes.
struct ReflectedType {Type target=Type::invalid;std::uint32_t implementation=0;Type source=Type::invalid;auto operator<=>(const ReflectedType&) const=default;};
using Value = std::variant<std::int32_t, std::int64_t, double, bool, std::u16string,
    std::shared_ptr<Aggregate>, std::shared_ptr<Cell>, NilString, std::shared_ptr<TextFile>, char16_t, std::uint16_t,
    std::uint8_t, std::int8_t, std::int16_t, std::uint32_t, std::uint64_t, BigInteger, EnumValue, NewSetValue, ReflectedType, float>;
struct Cell { Type type; Value value; std::weak_ptr<Aggregate> list_owner{}; };
enum class SequenceTransform { select, where, flatmap, take_while, skip_while };
inline bool predicate_transform(SequenceTransform method) {
    return method==SequenceTransform::where || method==SequenceTransform::take_while || method==SequenceTransform::skip_while;
}
enum class GeneratorMethod { index_sequence, index_array, matrix, iterate_one, iterate_two, sequence_one, sequence_two, array_one, array_two, while_one, while_two };
struct GeneratorState {
    Value first=std::int32_t{0}, second=std::int32_t{0}, pending=std::int32_t{0}, current=std::int32_t{0};
    std::uint64_t index=0;
    bool positioned=false, available=false;
};
enum class SequenceProvider { school_ip_hosts, school_ip_binary, array, list, repeat, range, stepped_range, big_range, partition, real_range, partial_sum, slice, concat, string, transform, zip, generated, cartesian, cartesian_power, combinatorics, array_view, matrix_lines, file_lines, text_lines, hash_set, new_set, ordinal_range, random, directory, dictionary_entries, dictionary_keys, dictionary_values, user_source, set_query, sorted_set, sorted_set_reverse, sorted_dictionary, grouping, grouped_values };
inline bool dictionary_provider(SequenceProvider provider){return provider==SequenceProvider::dictionary_entries || provider==SequenceProvider::dictionary_keys || provider==SequenceProvider::dictionary_values;}
inline bool collection_sequence(SequenceProvider provider) { return provider==SequenceProvider::array || provider==SequenceProvider::list || provider==SequenceProvider::sorted_set || provider==SequenceProvider::sorted_dictionary; }
struct BigRangeState {
    BigInteger last,step,current;
    std::uint64_t index=0;
    bool positioned=false,available=false;
};
struct PartitionState {
    double last=0,step=0,current=0;
    std::uint64_t index=0;
    bool positioned=false,available=false;
};
struct RealRangeState {
    double last=0,step=0;
    std::int32_t prefix=0;
    bool snap=false,direct=false,initialized=false;
};
struct PartialSumState {
    std::shared_ptr<Aggregate> iterator;
    Value total=std::int32_t{0};
    std::uint64_t index=0;
    bool positioned=false,available=false;
};
enum class SequenceSlice { take,skip,take_last,skip_last,reverse,default_if_empty,order,order_descending,order_ordinal,order_descending_ordinal };
inline bool ordered_slice(SequenceSlice method){return method>=SequenceSlice::order && method<=SequenceSlice::order_descending_ordinal;}
inline bool ordinal_order(SequenceSlice method){return method==SequenceSlice::order_ordinal || method==SequenceSlice::order_descending_ordinal;}
inline bool descending_order(SequenceSlice method){return method==SequenceSlice::order_descending || method==SequenceSlice::order_descending_ordinal;}
struct SliceState {
    std::shared_ptr<Aggregate> iterator;
    std::deque<std::shared_ptr<Cell>> buffer;
    std::shared_ptr<Cell> spare;
    Value current=std::int32_t{0};
    std::uint64_t index=0,source_index=0,work=0;
    bool positioned=false,available=false,ended=false,buffered=false,running=false;
};
struct ConcatState {
    std::shared_ptr<Aggregate> iterator;
    Value current=std::int32_t{0};
    std::uint64_t index=0,source_index=0,work=0;
    bool positioned=false,available=false,second=false,ended=false;
};
struct TransformState {
    std::shared_ptr<Aggregate> iterator,inner;
    Value current=std::int32_t{0};
    std::uint64_t index=0,source_index=0,inner_index=0,work=0;
    bool positioned=false,available=false,ended=false,prefix_done=false,running=false;
};
struct ZipState {
    std::vector<std::shared_ptr<Aggregate>> iterators;
    Value current=std::int32_t{0};
    std::uint64_t index=0;
    bool positioned=false,available=false;
};
struct CartesianState {
    std::array<std::shared_ptr<Aggregate>,5> iterators{};
    std::array<Value,5> values{};
    std::array<std::uint64_t,5> indices{};
    Value current=std::int32_t{0};
    std::uint64_t index=0,work=0;
    std::size_t depth=0;
    bool positioned=false,available=false,initialized=false;
};
struct CartesianPowerState {
    std::vector<std::size_t> digits;
    Value current=std::int32_t{0};
    std::uint64_t index=0,work=0;
    std::size_t source_count=0;
    bool positioned=false,available=false;
};
enum class CombinatorMethod { combinations, permutations, partial_permutations };
struct CombinatorState {
    std::vector<std::size_t> indices,order;
    std::shared_ptr<Aggregate> combination,selected,result;
    Value current=std::int32_t{0};
    std::uint64_t index=0,work=0;
    std::size_t source_count=0,width=0;
    bool positioned=false,available=false;
};
enum class ArrayViewMethod { indices, matching_indices, with_indices, by_row, by_column };
struct ArrayViewState {
    Value current=std::int32_t{0};
    std::uint64_t index=0,work=0;
    std::size_t next=0,bound=0;
    bool initialized=false,positioned=false,available=false;
};
enum class ListCopy { all, offset, range };
enum class ListCapacity { get, set, ensure, trim, construct };
enum class ListOperation { remove, insert, get_range, remove_range, index, index_from, index_range, last, last_from, last_range };
enum class MatrixBuild { flat_values, jagged_values, rows_arrays, columns_arrays, rows_sequences, columns_sequences, rows_flat, columns_flat };
enum class CollectionOperation { fill_value, fill_function, transform, convert_all, for_each, replace };
enum class ArrayOperation { fill_array, fill_matrix, transpose, size, equal_array, equal_matrix, index, index_from, index_range, last, last_from, last_range,
    ml_encode_labels,ml_encode_labels_classes,ml_encode_labels_int,ml_transform_labels,ml_transform_labels_int,
    ml_decode_labels,ml_unique_labels,graph_path,plot_line,plot_markers,plot_change,graph_pixels,graphabc_path };
enum class MatrixMethod { row, column, row_sequence, column_sequence, rows, columns, row_sequences, column_sequences, swap_rows, swap_columns, set_row, set_column, slice_indices, slice_range };
struct MatrixLineState {
    Value current=std::int32_t{0};
    std::uint64_t index=0;
    std::size_t bound=0;
    bool initialized=false,positioned=false,available=false;
};
struct FileLineState;struct TextLineState;struct RandomSequenceState;struct DirectorySequenceState;
enum class SequenceSetMethod { distinct, unite, intersect, subtract };
struct SequenceSetState;
struct ProtocolCursor {Type protocol=Type::invalid;Value receiver=std::int32_t{0};std::uint64_t index=0;bool positioned=false,available=false;};
struct SequenceState {
    std::shared_ptr<Aggregate> source;
    SequenceProvider provider=SequenceProvider::school_ip_hosts;
    std::uint64_t first=0,count=0,version=0;
    bool started=false,disposed=false,source_captured=false;
    std::int32_t step=1;
    bool exhaustion_overflow=false;
    std::shared_ptr<Cell> seed;
    std::shared_ptr<BigRangeState> big_range;
    std::shared_ptr<PartitionState> partition;
    std::shared_ptr<RealRangeState> real_range;
    std::shared_ptr<PartialSumState> partial;
    std::size_t nesting=0;
    SequenceSlice slice_method=SequenceSlice::take;
    std::int32_t slice_count=0;
    std::shared_ptr<SliceState> slice;
    std::shared_ptr<Aggregate> second_source;
    std::shared_ptr<ConcatState> concat;
    std::shared_ptr<TransformState> transform;
    std::vector<std::shared_ptr<Aggregate>> sources;
    std::shared_ptr<ZipState> zip;
    std::size_t callback=0;
    std::shared_ptr<Aggregate> callable; // Capture the selected value independently of its variable.
    SequenceTransform transform_method=SequenceTransform::select;
    GeneratorMethod generator_method=GeneratorMethod::index_sequence;
    std::int32_t generator_from=0;
    std::shared_ptr<Cell> second_seed;
    std::shared_ptr<GeneratorState> generator;
    std::shared_ptr<CartesianState> cartesian;
    std::shared_ptr<CartesianPowerState> power;
    std::int32_t power_count=0;
    Type power_array_type=Type::invalid;
    CombinatorMethod combinator_method=CombinatorMethod::combinations;
    std::shared_ptr<CombinatorState> combinator;
    ArrayViewMethod view_method=ArrayViewMethod::indices;
    std::shared_ptr<ArrayViewState> view;
    MatrixMethod matrix_method=MatrixMethod::row_sequence;
    std::int32_t matrix_index=0;
    std::shared_ptr<MatrixLineState> matrix_line;
    std::shared_ptr<FileLineState> file_line;
    std::shared_ptr<TextFile> text_input;
    std::shared_ptr<TextLineState> text_line;
    std::shared_ptr<HashSetCursor> hash_cursor;
    std::shared_ptr<RandomSequenceState> random;
    std::shared_ptr<DirectorySequenceState> directory;
    std::shared_ptr<ProtocolCursor> protocol_cursor{};
    SequenceSetMethod set_method=SequenceSetMethod::distinct;
    std::shared_ptr<SequenceSetState> set_query{};
};
struct EnumeratorState {
    std::shared_ptr<Aggregate> prototype,cursor;
    std::shared_ptr<Cell> boxed;
    std::uint64_t index=0;
    bool available=false,finished=false,disposed=false;
};
struct ListStorage { std::vector<std::shared_ptr<Cell>> cells; };
struct EndpointNode {
    explicit EndpointNode(Value item):value(std::move(item)) {}
    ~EndpointNode() {
        // Keep releasing an unshared chain on this stack frame.
        while (next && next.use_count()==1) {
            auto node=std::move(next);
            next=std::move(node->next);
        }
    }
    Value value;
    std::shared_ptr<EndpointNode> next;
};
struct EndpointStorage {
    std::shared_ptr<EndpointNode> head,tail;
};
struct Aggregate {
    Type type;
    std::vector<std::shared_ptr<Cell>> items;
    bool nil = false;
    bool boxed = false; // A record stored through an interface has reference identity.
    std::size_t count = 0; // Logical size of DynArray and SimpleSet; items holds capacity.
    std::size_t list_capacity = 0; // Logical capacity of the current physical List backing array.
    std::shared_ptr<ListStorage> list_storage{};
    std::size_t rows = 0, columns = 0; // Shape of a rectangular rank-two array.
    std::uint64_t version = 0; // List enumerators detect successful writes and structural changes.
    std::unique_ptr<EndpointStorage> ends;
    std::unique_ptr<LinkedLinks> links;
    std::unique_ptr<SequenceState> sequence;
    std::unique_ptr<EnumeratorState> enumerator;
    std::optional<std::size_t> routine; // Native routine identity, independent of host runtimes.
    std::vector<std::shared_ptr<Cell>> captures;
    std::shared_ptr<Aggregate> delegate_source{}; // Target of a converted delegate's Invoke method.
    std::shared_ptr<const TextEncoding> encoding{};
    std::shared_ptr<IniState> ini{};
    std::shared_ptr<StringBuilderState> builder{};
    std::shared_ptr<NumberFormatState> number_format{};
    std::shared_ptr<BinaryFile> binary{};
    std::shared_ptr<HashSetState> hash_set{};
    std::shared_ptr<Aggregate> ordering{};
    std::shared_ptr<SortedSetViewState> sorted_view{};
    std::weak_ptr<Aggregate> dictionary_keys{},dictionary_values{};
};
Type value_type(const Value& value);
// Use only where Pascal string operations explicitly treat nil as empty.
const std::u16string& string_text(const Value& value);
int compare_strings(const Value& left, const Value& right);
std::u16string from_utf8(std::string_view text);
std::string to_utf8(std::u16string_view text, bool replace_invalid = false);

enum class Op {
    push, load, store, convert, negate, logical_not,
    add, subtract, multiply, divide_real, divide_int, modulo,
    equal, not_equal, less, less_equal, greater, greater_equal,
    jump, jump_false, print, newline, read_line, halt, call_builtin,
    make_default, ref_local, load_global, store_global, ref_global, store_ref,
    get_index, ref_index, get_field, ref_field, array_new, array_literal, length, resize_array,
    call_user, return_user, drop, list_add, list_remove, list_clear, list_contains,
    read_lines, write_lines, array_copy, array_high, sequence_sort, sequence_fill, mutate_string, increment, read_value,
    endpoint_call, buffer_call, association_call, linked_call, file_print, file_newline, file_read, file_skip_line, file_output,
    iteration_version, iteration_check, set_character, random_array, fill_random_array, sequence_mutate, swap_values, write_array,
    bit_not, bit_and, bit_or, bit_xor, shift_left, shift_right, read_console, read_array, console_output, array_query, write_matrix, object_text, print_output, try_read, convert_string, try_parse, val, string_read, string_array, school_list, replace_last, replace_many, school_fold, tuple_literal, school_pair, school_minmax, school_table_print, school_table_new, school_ip, sequence_begin, sequence_count, sequence_array, sequence_wrap, swap_substrings, sequence_list, sequence_query, sequence_snapshot, sequence_repeat, sequence_range, sequence_resume, sequence_partition, sequence_aggregate, sequence_partial, sequence_slice, sequence_concat, sequence_equal, sequence_default, sequence_select, sequence_where, sequence_predicate, sequence_flatmap, sequence_zip, sequence_takewhile, sequence_skipwhile, routine_value, call_value, sequence_select_value, sequence_where_value, sequence_flatmap_value, sequence_takewhile_value, sequence_skipwhile_value, sequence_predicate_value, sequence_zip_value, fresh_local, generator, sequence_cartesian, sequence_cartesian_value, cartesian_power, combinations, permutations, partial_permutations, next_permutation, array_view, matrix_operation, array_operation, collection_operation, matrix_build, list_operation, list_bulk, list_capacity, list_copy, construct_user, encoding_call, sequence_dispose, text_lines, for_step_check, enum_call, comparable_call, ini_call, compound_call, store_index, store_field, hash_set_call, new_set_call, empty_call, print_call, sequence_join, ordinal_range_call, real_interval_call, random_sequence, directory_sequence, type_operation, dictionary_call, enumerator_call, interface_cast, interface_call, comparer_create, sort_call, sequence_set, pointer_call, object_cast, sorted_set_call,
    call_base_constructor, initialize_base_fields, call_virtual, client_server_run, utils_benchmark, utils_eval_object, database_null, utils_record_bytes, guid_call, date_offset_call, sql_scalar_call, sql_decimal_call, sql_money_call, sql_date_time_call, sql_guid_call, sql_binary_call, countries_call, reflection_call, require_method_target, sequence_group, grouped_values
};

enum class PointerMethod { allocate, release, load, reference };

enum class SequenceQuery { any, first, last, first_default, last_default, element, element_default, contains, single, single_default, contains_comparer };
inline bool sequence_query_contains(SequenceQuery method) { return method==SequenceQuery::contains || method==SequenceQuery::contains_comparer; }
inline bool sequence_query_index(SequenceQuery method) { return method==SequenceQuery::element || method==SequenceQuery::element_default; }
inline Type sequence_query_result(Type element,SequenceQuery method) {
    return method==SequenceQuery::any || sequence_query_contains(method) ? Type::boolean : element;
}
enum class PredicateQuery { any,all,count,first,first_default,last,last_default,single,single_default };
inline Type predicate_query_result(Type element,PredicateQuery method) {
    return method==PredicateQuery::any || method==PredicateQuery::all ? Type::boolean : method==PredicateQuery::count ? Type::integer : element;
}
enum class SequenceAggregate { sum, average, product };
inline bool numeric_sequence_element(Type element) {
    return element==Type::integer || element==Type::int64 || element==Type::real || element==Type::single || element==Type::big_integer;
}
inline bool partial_sum_element(Type element) { return numeric_sequence_element(element) && element!=Type::int64 && element!=Type::single; }
inline Type sequence_aggregate_result(Type element,SequenceAggregate method) {
    return method==SequenceAggregate::average ? element==Type::single ? Type::single : Type::real : method==SequenceAggregate::product && element==Type::integer ? Type::int64 : element;
}
enum class SchoolFold { gcd, lcm };

enum class SchoolList { digits, digits_big, digits_to_int64, digits_to_big, primes, primes_range, first_primes, factors, prime_divisors, factors_count, prime_divisors_count, divisors, divisors_count };
inline bool school_factor_method(SchoolList method) { return method>=SchoolList::factors; }
inline bool school_list_count(SchoolList method) {
    return method==SchoolList::factors_count || method==SchoolList::prime_divisors_count || method==SchoolList::divisors_count;
}
inline std::vector<Type> school_list_parameters(SchoolList method, Type list, Type element=Type::integer) {
    if (school_factor_method(method)) return {element};
    if (method==SchoolList::digits) return {Type::int64,Type::integer};
    if (method==SchoolList::digits_big) return {Type::big_integer,Type::integer};
    if (method==SchoolList::digits_to_int64 || method==SchoolList::digits_to_big) return {list,Type::integer};
    if (method==SchoolList::primes_range) return {Type::integer,Type::integer};
    return {Type::integer};
}
inline Type school_list_result(SchoolList method, Type list) { return school_list_count(method) ? Type::integer : method==SchoolList::digits_to_int64 ? Type::int64 : method==SchoolList::digits_to_big ? Type::big_integer : list; }

enum class StringArray { words, words_array, lines, integers, integers_count, reals, reals_separator, integers64 };
inline bool string_array_parameter(StringArray method) {
    return method==StringArray::words || method==StringArray::words_array || method==StringArray::integers_count || method==StringArray::reals_separator;
}
inline Type string_array_element(StringArray method) {
    if (method==StringArray::integers64) return Type::int64;
    return method==StringArray::words || method==StringArray::words_array || method==StringArray::lines ? Type::string
        : method==StringArray::integers || method==StringArray::integers_count ? Type::integer : Type::real;
}

enum class StringRead { integer, real, word, is_empty, try_integer, try_real, member_integer, member_real, member_word };
inline bool string_read_try(StringRead method) { return method==StringRead::try_integer || method==StringRead::try_real; }
inline bool string_read_member(StringRead method) { return method>=StringRead::member_integer; }
inline StringRead string_read_base(StringRead method) {
    return method==StringRead::member_integer ? StringRead::integer : method==StringRead::member_real ? StringRead::real : method==StringRead::member_word ? StringRead::word : method;
}
inline Type string_read_number(StringRead method) { return method==StringRead::try_real ? Type::real : Type::integer; }
inline Type string_read_result(StringRead method) {
    method=string_read_base(method);
    return method==StringRead::integer ? Type::integer : method==StringRead::real ? Type::real : method==StringRead::word ? Type::string : Type::boolean;
}

enum class ArrayQuery { length, upper_bound, lower_bound, rank, length_or_zero };

enum class SequenceMutation { reverse, reverse_range, shuffle, shuffle_result, swap_indices };
inline bool mutation_indices(SequenceMutation method) { return method==SequenceMutation::reverse_range || method==SequenceMutation::swap_indices; }
inline bool mutation_result(SequenceMutation method) { return method==SequenceMutation::shuffle_result || method==SequenceMutation::swap_indices; }

enum class RandomArrayMethod { integer, scaled_real, rounded_real, ranged_real };
inline Type random_array_element(RandomArrayMethod method) { return method==RandomArrayMethod::integer ? Type::integer : Type::real; }
inline std::vector<Type> random_array_parameters(RandomArrayMethod method) {
    if (method==RandomArrayMethod::integer) return {Type::integer,Type::integer};
    if (method==RandomArrayMethod::rounded_real) return {Type::real,Type::real,Type::integer};
    return {Type::real,Type::real};
}
enum class TextOutput { write, writeln, print, println };

struct Instruction {
    Op op = Op::halt;
    Type type = Type::invalid;
    std::size_t operand = 0;
    SourceLocation location;
};

enum class MemberAccess { public_member, private_member, protected_member, internal_member, explicit_interface_member };
inline bool valid_member_access(MemberAccess access) {
    return access>=MemberAccess::public_member && access<=MemberAccess::internal_member;
}
struct Local {
    std::string name;
    Type type = Type::invalid;
    bool global = true;
    MemberAccess access=MemberAccess::public_member;
};

enum class CompoundKind { array, record, list, stack, queue, dynarray, simple_set, association, linked_node, linked_list, single_node, tuple, school_address, school_ip, sequence, callable, object_class, encoding, enumeration, ini_file, hash_set, new_set, empty_collection, dictionary, dictionary_keys, dictionary_values, enumerator, user_interface, comparable_interface, comparer_interface, comparer, equatable_interface, equality_comparer_interface, equality_comparer, collection_interface, list_interface, dictionary_interface, set_interface, binary_file, fixed_array, typed_pointer, boxed_object, string_builder, number_format, sorted_set, sorted_dictionary, sorted_list };
inline bool ordered_dictionary_kind(CompoundKind kind) {
    return kind==CompoundKind::sorted_dictionary || kind==CompoundKind::sorted_list;
}
inline bool dictionary_kind(CompoundKind kind) {
    return kind==CompoundKind::dictionary || ordered_dictionary_kind(kind);
}
enum class NativeRecord { none, ordinal_range, real_interval, key_value_pair, dictionary_enumerator, collection_enumerator, complex, date_time, time_span, decimal_value, guid, date_time_offset, sql_scalar, sql_decimal, sql_money, sql_date_time, sql_guid, sql_binary };
inline bool node_kind(CompoundKind kind) { return kind == CompoundKind::linked_node || kind == CompoundKind::single_node; }
inline bool indexed_sequence(CompoundKind kind) { return kind == CompoundKind::array || kind == CompoundKind::list; }
inline bool enumerable_collection(CompoundKind kind) { return indexed_sequence(kind) || kind==CompoundKind::sorted_set || kind==CompoundKind::hash_set || kind==CompoundKind::new_set || dictionary_kind(kind) || kind==CompoundKind::dictionary_keys || kind==CompoundKind::dictionary_values; }
inline bool endpoint_collection(CompoundKind kind) { return kind == CompoundKind::stack || kind == CompoundKind::queue; }
inline bool buffer_collection(CompoundKind kind) { return kind == CompoundKind::dynarray || kind == CompoundKind::simple_set; }
enum class BufferMethod { construct, add, insert, remove, find, contains, reserve, resize, count, capacity, get, set, to_string, print, println };
inline bool buffer_method_allowed(CompoundKind kind, BufferMethod method) {
    if (!buffer_collection(kind)) return false;
    if (kind == CompoundKind::dynarray) return method != BufferMethod::contains;
    return method == BufferMethod::add || method == BufferMethod::remove || method == BufferMethod::contains
        || method >= BufferMethod::to_string;
}
inline std::vector<Type> buffer_parameters(CompoundKind kind, Type element, BufferMethod method) {
    switch (method) {
    case BufferMethod::construct: case BufferMethod::reserve: case BufferMethod::resize: case BufferMethod::get: return {Type::integer};
    case BufferMethod::insert: case BufferMethod::set: return {Type::integer,element};
    case BufferMethod::remove: return {kind == CompoundKind::simple_set ? element : Type::integer};
    case BufferMethod::add: case BufferMethod::find: case BufferMethod::contains: return {element};
    default: return {};
    }
}
inline Type buffer_result(Type receiver, Type element, BufferMethod method) {
    switch (method) {
    case BufferMethod::construct: return receiver;
    case BufferMethod::get: return element;
    case BufferMethod::count: case BufferMethod::capacity: case BufferMethod::find: return Type::integer;
    case BufferMethod::contains: return Type::boolean;
    case BufferMethod::to_string: return Type::string;
    default: return Type::unit;
    }
}
enum class EndpointMethod { add, remove, top, is_empty, to_string, print, println };
inline Type endpoint_result(Type element, EndpointMethod method) {
    if (method == EndpointMethod::remove || method == EndpointMethod::top) return element;
    if (method == EndpointMethod::is_empty) return Type::boolean;
    if (method == EndpointMethod::to_string) return Type::string;
    return Type::unit;
}
struct CallableParameter {
    Type type;
    bool by_reference = false, variadic = false;
    auto operator<=>(const CallableParameter&) const = default;
};
struct EnumMember {std::string name,text;std::int32_t value=0;};
enum class CompoundMethod {
    text_add,text_integer,text_real,text_repeat,big_add,big_subtract,big_multiply,
    list_add,list_range,endpoint_add,list_concat,list_repeat,list_repeat_reverse,
    array_concat,array_repeat,array_repeat_reverse,string_in,string_contains,sequence_in,matrix_in,
    array_concat_byte_integer,array_concat_integer_byte,
    array_concat_shortint_integer,array_concat_integer_shortint,
    array_concat_smallint_integer,array_concat_integer_smallint,
    array_concat_word_integer,array_concat_integer_word,
    array_concat_longword_integer,array_concat_integer_longword,
    array_concat_int64_integer,array_concat_integer_int64,
    array_concat_uint64_integer,array_concat_integer_uint64
};
enum class IniMethod {construct,save,file_name,write_string,read_string,write_integer,read_integer,write_boolean,read_boolean,to_string,equals,get_hash_code,initialize};
enum class ComparableMethod {in_range,between,clamp,ordinal_in_range,ordinal_between,clamp_top,clamp_bottom,compare_to};
enum class EnumMethod {construct,ordinal,successor,predecessor,has_flag,to_string,bit_and,bit_or,bit_xor,low,high,low_value,high_value,format,has_flag_nil};
enum class InterfaceMemberKind { method,get,set };
struct InterfaceMember {std::string name;Type result=Type::unit;std::vector<CallableParameter> parameters{};InterfaceMemberKind kind=InterfaceMemberKind::method;bool default_indexer=false;bool operator==(const InterfaceMember&) const=default;};
struct InterfaceImplementation {Type target=Type::invalid;std::vector<std::size_t> routines{};};
struct InterfaceData {std::vector<Type> parents{};std::vector<InterfaceMember> members{};std::vector<InterfaceImplementation> implementations{};};
struct InterfaceStorage {
    std::unique_ptr<InterfaceData> value{};
    InterfaceStorage()=default;InterfaceStorage(const InterfaceStorage&);~InterfaceStorage();
    InterfaceStorage(InterfaceStorage&&)=default;InterfaceStorage& operator=(InterfaceStorage&&)=default;
    InterfaceStorage& operator=(const InterfaceStorage&);
    const InterfaceData& read()const{static const InterfaceData empty;return value ? *value : empty;}
    InterfaceData& edit(){if(!value)value=std::make_unique<InterfaceData>();return *value;}
};
struct TypeInfo {
    std::string name;
    CompoundKind kind = CompoundKind::array;
    Type element = Type::invalid;
    std::vector<Local> fields;
    Type key = Type::invalid;
    unsigned rank = 1;
    std::vector<CallableParameter> parameters{};
    std::vector<EnumMember> enum_members{};
    bool enum_flags=false;
    NativeRecord native_record=NativeRecord::none;
    std::string display_name{}; // Original declaration spelling, independent of lookup folding.
    InterfaceStorage interfaces{};
    bool abstract_class=false;
};
inline bool ordinal_range_type(const TypeInfo& type){return type.native_record==NativeRecord::ordinal_range;}
inline bool real_interval_type(const TypeInfo& type){return type.native_record==NativeRecord::real_interval;}
inline bool complex_number_type(const TypeInfo& type){return type.native_record==NativeRecord::complex;}
inline bool key_value_pair_type(const TypeInfo& type){return type.native_record==NativeRecord::key_value_pair;}
inline bool dictionary_enumerator_type(const TypeInfo& type){return type.native_record==NativeRecord::dictionary_enumerator;}
inline bool collection_enumerator_type(const TypeInfo& type){return type.native_record==NativeRecord::collection_enumerator;}
inline bool database_null_type(const TypeInfo& type){return type.kind==CompoundKind::object_class && type.name=="$system.dbnull";}
inline bool object_structure_type(const std::vector<TypeInfo>& types,Type type) {
    if(!compound(type) || static_cast<unsigned>(type)-64U>=types.size())return false;
    const auto kind=types[static_cast<unsigned>(type)-64U].kind;
    return kind==CompoundKind::record || kind==CompoundKind::enumeration;
}
inline bool enumerable_collection(const TypeInfo& type){return enumerable_collection(type.kind) || ordinal_range_type(type);}
enum class AssociationMethod { get, set, to_string, print, println };
inline std::vector<Type> association_parameters(const TypeInfo& info, AssociationMethod method) {
    if (method == AssociationMethod::get) return {info.key};
    if (method == AssociationMethod::set) return {info.key,info.element};
    return {};
}
inline Type association_result(const TypeInfo& info, AssociationMethod method) {
    if (method == AssociationMethod::get) return info.element;
    if (method == AssociationMethod::to_string) return Type::string;
    return Type::unit;
}
enum class LinkedMethod { construct, first, last, add_first, add_last, remove_first, remove_last,
    add_before, add_after, remove, to_string, print, println, value, set_value, prev, next, set_next };
inline bool linked_text_method(LinkedMethod method) {
    return method == LinkedMethod::to_string || method == LinkedMethod::print || method == LinkedMethod::println;
}
inline bool linked_method_allowed(CompoundKind kind, LinkedMethod method) {
    if (kind == CompoundKind::single_node) return method == LinkedMethod::construct || method == LinkedMethod::value
        || method == LinkedMethod::set_value || method == LinkedMethod::next || method == LinkedMethod::set_next;
    if (kind == CompoundKind::linked_node) return method == LinkedMethod::construct || (method >= LinkedMethod::value && method <= LinkedMethod::next);
    return kind == CompoundKind::linked_list && method >= LinkedMethod::first && method <= LinkedMethod::println;
}
inline std::vector<Type> linked_parameters(Type receiver, const TypeInfo& info, LinkedMethod method) {
    switch (method) {
    case LinkedMethod::construct:
        if (info.kind == CompoundKind::single_node) return {info.element,receiver};
        return {info.element,receiver,receiver};
    case LinkedMethod::set_next: return {receiver};
    case LinkedMethod::add_first: case LinkedMethod::add_last: case LinkedMethod::set_value: return {info.element};
    case LinkedMethod::add_before: case LinkedMethod::add_after: return {info.key,info.element};
    case LinkedMethod::remove: return {info.key};
    default: return {};
    }
}
inline Type linked_result(Type receiver, const TypeInfo& info, LinkedMethod method) {
    if (method == LinkedMethod::construct || method == LinkedMethod::prev || method == LinkedMethod::next) return receiver;
    if (method == LinkedMethod::first || method == LinkedMethod::last) return info.key;
    if (method == LinkedMethod::value) return info.element;
    if (method == LinkedMethod::to_string) return Type::string;
    return Type::unit;
}
struct Parameter {
    std::size_t local; Type type;
    bool by_reference = false, variadic = false, read_only = false;
    std::string display_name{};
    // A missing pointer means no metadata constant; NilString denotes a null constant.
    std::shared_ptr<const Value> reflected_default{};
};
struct Routine {
    std::string name;
    Type result = Type::unit;
    std::size_t result_local = 0;
    std::vector<Parameter> parameters;
    std::vector<std::size_t> locals;
    std::vector<Instruction> code;
    std::vector<std::size_t> captures{};
    Type owner=Type::invalid; // Closed receiver type for native instance method bodies.
    bool constructor=false;
    MemberAccess access=MemberAccess::public_member;
    std::optional<std::size_t> virtual_root;
    bool abstract_method=false;
    bool object_to_string_override=false;
    bool object_equals_override=false, object_hash_override=false;
};

inline bool callable_matches(const TypeInfo& type, const Routine& routine) {
    if (routine.constructor || type.kind!=CompoundKind::callable || type.element!=routine.result || type.parameters.size()!=routine.parameters.size()) return false;
    for (std::size_t n=0;n<type.parameters.size();++n)
        if (type.parameters[n].type!=routine.parameters[n].type || type.parameters[n].by_reference!=routine.parameters[n].by_reference) return false;
    return true;
}

struct FixedArrayShape { Type type=Type::invalid,index=Type::integer;std::int32_t lower=0,upper=0; };
struct StaticField {std::string name;std::size_t local=0;MemberAccess access=MemberAccess::public_member;};
struct StaticClass {Type owner=Type::invalid;std::size_t state=0,initializer=0;std::vector<StaticField> fields;};
struct StaticMethod {Type owner=Type::invalid;std::string name;std::size_t routine=0;MemberAccess access=MemberAccess::public_member;};
struct AttributeMetadata {Type type=Type::invalid;std::vector<Value> arguments{};};
struct PropertyMetadata {
    Type owner=Type::invalid;
    std::string name;
    Type type=Type::invalid;
    std::optional<std::size_t> getter,setter;
    std::vector<Type> indices;
    MemberAccess access=MemberAccess::public_member;
    bool default_indexer=false;
    std::string display_name{};
    std::vector<AttributeMetadata> attributes{};
    std::optional<std::size_t> declaration_order{};
};
using StaticProperty=PropertyMetadata;
struct ClientServerGlobals {std::size_t server_name,port;};
struct Program {
    std::vector<Value> constants;
    std::vector<Local> locals;
    std::vector<Instruction> code;
    std::vector<TypeInfo> types;
    std::vector<Routine> routines;
    std::optional<std::size_t> print_delimiter;
    std::optional<std::size_t> print_matrix_format;
    std::optional<std::size_t> default_encoding;
    std::optional<ClientServerGlobals> client_server;
    // Logical source-file stem, preserved when the editor executes a snapshot.
    std::string module_name = "Program";
    std::vector<FixedArrayShape> fixed_arrays;
    std::vector<StaticClass> static_classes;
    std::vector<StaticMethod> static_methods;
    std::vector<StaticProperty> static_properties;
    std::string source_namespace;
    std::vector<PropertyMetadata> instance_properties;
};
bool static_field_storage(const Program&,std::size_t);

// compile never executes user code; no module is returned on any diagnostic.
Program compile(std::string_view source, std::string_view module_name = "Program");
void verify(const Program& program);

struct GraphCommand;
struct GraphTextMetrics { double width=0, height=0; };
struct GraphImageSize { std::int32_t width=0, height=0; };

struct ExecutionOptions {
    std::uint64_t instruction_limit = 10'000'000;
    std::size_t output_limit = 1'048'576;
    std::function<bool()> cancelled;
    std::size_t allocation_limit = 1'048'576;
    std::size_t call_limit = 128;
    std::vector<std::u16string> arguments;
    std::u16string executable_name;
    // Separate bounded reserve for user Dispose during fault unwinding.
    std::uint64_t cleanup_instruction_limit = 10'000;
    std::size_t cleanup_allocation_limit = 4096;
    std::function<void(std::u16string_view,std::u16string_view,SourceLocation)> show_message;
    std::function<void(const GraphCommand&,SourceLocation)> graph;
    std::function<GraphTextMetrics(const GraphCommand&,SourceLocation)> graph_text_metrics;
    std::function<GraphImageSize(std::u16string_view,SourceLocation)> graph_image_size;
    std::function<GraphImageSize(SourceLocation)> graph_screen_size;
    std::function<std::uint32_t(const GraphCommand&,SourceLocation)> graph_pixel;
    // LoadWindow and FillWindow decode a fresh image and report its pixel dimensions.
    std::function<GraphImageSize(const GraphCommand&,SourceLocation)> graph_window_image;
};

// Returns the native program exit code; Halt stops this execution, not the host.
std::int32_t execute(const Program& program, std::istream& input, std::ostream& output,
             const ExecutionOptions& options = {});

} // namespace abc
