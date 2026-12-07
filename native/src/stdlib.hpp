#pragma once
#include "abc/core.hpp"
#include "graph_state.hpp"
#include "graphabc_runtime.hpp"
#include <span>

namespace abc { class FileContext; class RandomContext; class ConsoleInput; class TimeContext; class ProgramEnvironment; class SocketContext; struct SchoolContext; struct Values; struct NumberFormatSettings; }
namespace abc::stdlib {
enum class Function {
    abs, sqr, sign, minimum, maximum, sin, sinh, cos, cosh, tan, tanh,
    arcsin, arccos, arctan, exp, ln, log2, log10, logn, sqrt, cbrt, isqrt,
    power, round, trunc, int_part, frac, floor, ceil, deg_to_rad, rad_to_deg, atan2, hypot, lerp, remap, gcd, lcm,
    length, copy, pos, last_pos, concat,
    trim, trim_left, trim_right, left_str, right_str, reverse_string, compare_str,
    int_to_str, str_to_int, str_to_int64, str_to_real, parse_real, is_integer, is_real, to_integer_default, to_real_default, float_to_str,
    resize_string, insert_string, delete_string, string_pad_left, string_pad_right, string_substring, string_insert_at, string_remove_at, read_all_text, write_all_text, file_exists,
    get_dir, change_dir, make_dir, remove_dir, create_dir, try_remove_dir, delete_file, set_current_dir, change_extension,
    rename_file, rename_directory, ordinal, character, integer_cast, successor, predecessor, string_of_char, repeat_string, to_digit, string_length,
    character_lower, character_upper, character_letter, character_digit, character_is_lower, character_is_upper, character_code, string_lower, string_upper,
    big_cast, big_parse, big_real_divide, big_zero, big_one, big_even,
    files_read_to_end, files_write_string,
    random_reset, random_integer, random_real, random_char, random_rounded,
    console_read, console_readln, console_line, console_token, format_value,
    school_bin, school_oct, school_hex, school_dec, school_dec_big, school_to_base, school_bin_format, school_perfect_square, school_is_prime, school_imp, school_replace_many, school_translate, school_gcd_alias, school_lcm_alias, school_sin_degrees, school_cos_degrees, school_tan_degrees,
    text_assign, text_reset, text_rewrite, text_append, text_close, text_flush,
    text_eof, text_eoln, text_seek_eof, text_seek_eoln, text_open_read, text_open_write, text_open_append,
    text_read, text_read_line, text_read_word, text_skip_line, text_name, text_full_name, text_read_end, text_erase, text_rename,
    windows_character, windows_ordinal, regex_is_match, regex_match_value, assertion, milliseconds, milliseconds_delta, sleep, extract_file_name, extract_file_ext, extract_file_path, extract_file_dir, extract_file_drive, expand_file_name, command_line_count, command_line_parameter, executable_name, pascal_version, disk_free, disk_size, terminate_program, reflected_type_name, single_cast, str_to_single,
    subrange_integer_cast, clip_short_string, get_short_string_char, set_short_string_char, resize_short_string, insert_short_string,
    read_short_string, read_short_string_from_file,
    socket_server, socket_client, socket_accept, socket_connect, socket_send, socket_receive, socket_close,
    send_command, request_command, eval_int, eval_real, eval_boolean, eval_string, show_message, graph_wpf,
    translate_message, slice_from, slice_to, slice_validate, slice_count, nil_sequence_source, contains_reference_types, string_slice_assignment, string_slice,
    framework_float_parse, framework_float_try_parse, sf_remin, sf_remax, array_extrema_bounds, empty_sequence, minmax_params_count,
    system_tick_count,resolve_random_seed,vector_length,vector_values_nil,vector_format_value,
    ml_label_integer,ml_vector_nil,ml_vector_lengths,vector_integer_value,vector_slice_range,vector_nonempty,
    vector_operator_lengths,vector_divisor,matrix_size,matrix_rows_empty,matrix_vector_nil,matrix_rows_match,
    matrix_axis_index,matrix_row_slice_range,matrix_dimensions,matrix_nonempty_rows,matrix_square,matrix_argument_nil,
    matrix_eigen_finite,matrix_eigen_argument,matrix_eigen_convergence,
    matrix_pca_argument,matrix_pca_iterations,
    matrix_solver_lengths,matrix_solver_not_spd,matrix_cholesky_square,matrix_solver_singular,matrix_solver_argument,
    metrics_argument, string_replace, drawing_color, graph_abc
};
inline bool typed_utils_eval(Function function) {
    return function>=Function::eval_int && function<=Function::eval_string;
}
inline std::optional<std::size_t> string_mutation_reference(Function function) {
    switch(function) {
    case Function::resize_string: case Function::delete_string: case Function::resize_short_string: case Function::read_short_string: case Function::string_slice_assignment: return 0;
    case Function::insert_string: case Function::insert_short_string: case Function::read_short_string_from_file: return 1;
    default: return {};
    }
}
struct Signature {
    std::string_view name;
    std::vector<Type> parameters;
    Type result;
    Function function;
    std::string_view unit = {}; // Empty means implicit PABCSystem; other units require uses.
    std::optional<std::size_t> reference_index{};
};
struct Context {
    FileContext& files;
    RandomContext& random;
    ConsoleInput& console;
    std::function<void(std::u16string_view,SourceLocation)> write_text;
    std::function<const Value&()> print_delimiter;
    const ExecutionOptions& options;
    SchoolContext& school;
    Values& values;
    TimeContext& timing;
    ProgramEnvironment& environment;
    SocketContext& sockets;
    std::function<std::pair<const Value&,std::int32_t>()> client_server_address;
    GraphState graph{};
    GraphABCState graph_abc{};
};
// One catalog is shared by the type checker, bytecode verifier and VM.
std::span<const Signature> signatures();
std::optional<Value> constant(std::string_view name,std::string_view unit = {});
Value invoke(std::size_t id, std::span<const Value> arguments, SourceLocation location, Context& context);
std::optional<Value> invoke_text(Function function, std::span<const Value> arguments, SourceLocation location);
std::optional<Value> mutate_text(Function function, std::span<const Value> arguments, SourceLocation location,Context& context,const std::shared_ptr<Cell>& target = {});
std::optional<Value> try_parse_number(Type type, const Value& source, SourceLocation location,bool single_groups=false,bool single_nil_zero=false);
double parse_provider_real(const Value&,const NumberFormatSettings&,SourceLocation);
bool unicode_whitespace(char16_t character);
std::pair<std::u16string,std::int32_t> read_string_word(const Value& source, std::int32_t position,
    SourceLocation location, const ExecutionOptions& options, bool skip_only=false);
std::pair<std::int32_t,std::int32_t> read_string_integer(const Value& source, std::int32_t position,
    SourceLocation location, const ExecutionOptions& options);
} // namespace abc::stdlib
