#include "stdlib.hpp"
#include "graph_runtime.hpp"
#include "graphabc_window.hpp"
#include "graph_style_members.hpp"
#include "turtle_calls.hpp"
#include "matrix_spectral.hpp"
#include "utils_eval.hpp"
#include <bit>
#include "diagnostics.hpp"
#include "files.hpp"
#include "file_names.hpp"
#include "environment.hpp"
#include "type_names.hpp"
#include "runtime_values.hpp"
#include "single.hpp"
#include "termination.hpp"
#include "disk_space.hpp"
#include "text_file.hpp"
#include "file_operations.hpp"
#include "sockets.hpp"
#include "integer_values.hpp"
#include "random.hpp"
#include "console_input.hpp"
#include "formatting.hpp"
#include "composite_format.hpp"
#include "number_format.hpp"
#include "school.hpp"
#include "unicode.hpp"
#include "big_integer_runtime.hpp"
#include "type_references.hpp"
#include "slice_bounds.hpp"
#include "string_slice.hpp"
#include "regex.hpp"
#include "timing.hpp"
#include "cp1251.hpp"
#include "floating_parse.hpp"
#include "string_replace.hpp"
#include "drawing_color.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <numeric>
#include <type_traits>

namespace abc::stdlib {
std::span<const Signature> signatures() {
    static const auto catalog = [] {
        std::vector<Signature> entries;
        auto add = [&](std::string_view name, std::vector<Type> parameters, Type result, Function function,
                std::string_view unit = {},std::optional<std::size_t> reference = {}) {
            entries.push_back({name,std::move(parameters),result,function,unit,reference});
        };
        add("milliseconds",{},Type::integer,Function::milliseconds);
        add("millisecondsdelta",{},Type::integer,Function::milliseconds_delta);
        add("sleep",{Type::integer},Type::unit,Function::sleep);
        add("$translate_message",{Type::string,Type::string},Type::string,Function::translate_message);
        add("$slice_from",{Type::integer,Type::integer},Type::integer,Function::slice_from);
        add("$slice_to",{Type::integer,Type::integer},Type::integer,Function::slice_to);
        add("$slice_validate",std::vector<Type>(5,Type::integer),Type::unit,Function::slice_validate);
        add("$slice_count",std::vector<Type>(3,Type::integer),Type::integer,Function::slice_count);
        add("$string_slice_assignment",{Type::string,Type::string,Type::integer,Type::integer,Type::integer,Type::integer,Type::integer},Type::unit,Function::string_slice_assignment);
        add("$string_slice",{Type::string,Type::integer,Type::integer,Type::integer,Type::integer,Type::integer},Type::string,Function::string_slice);
        add("$nil_sequence_source",{},Type::unit,Function::nil_sequence_source);
        add("halt",{},Type::unit,Function::terminate_program);
        add("halt",{Type::integer},Type::unit,Function::terminate_program);
        add("assert",{Type::boolean},Type::unit,Function::assertion);
        add("assert",{Type::boolean,Type::string},Type::unit,Function::assertion);
        add("assert",{Type::boolean,Type::string,Type::integer},Type::unit,Function::assertion);
        add("assert",{Type::boolean,Type::string,Type::string},Type::unit,Function::assertion);
        add("assert",{Type::boolean,Type::string,Type::string,Type::integer},Type::unit,Function::assertion);
        for (auto source:{Type::integer,Type::int64,Type::real,Type::word,Type::byte,Type::shortint,Type::smallint,Type::longword,Type::uint64,Type::character,Type::big_integer,Type::single}) {
            add("single",{source},Type::single,Function::single_cast);
            add("biginteger",{source},Type::big_integer,Function::big_cast);
            for (auto name:{"real","double"}) add(name,{source},Type::real,Function::big_cast);
        }
        for (auto target:{Type::integer,Type::int64,Type::word,Type::byte,Type::shortint,Type::smallint,Type::longword,Type::uint64,Type::character})
            add(target==Type::character ? "char" : type_name(target),{Type::big_integer},target,Function::big_cast);
        add("tobiginteger",{Type::string},Type::big_integer,Function::big_parse);
        for(const auto type:{Type::single,Type::real}) {
            add(type==Type::single ? "$single_parse" : "$double_parse",{Type::string},type,Function::framework_float_parse);
            add(type==Type::single ? "$single_try_parse" : "$double_try_parse",{Type::string,type},Type::boolean,Function::framework_float_try_parse,{},1);
        }
        add("ismatch",{Type::string,Type::string},Type::boolean,Function::regex_is_match);
        add("matchvalue",{Type::string,Type::string},Type::string,Function::regex_match_value);
        add("$big_real_divide",{Type::big_integer,Type::real},Type::real,Function::big_real_divide);
        add("$big_real_divide",{Type::real,Type::big_integer},Type::real,Function::big_real_divide);
        add("$big_zero",{Type::big_integer},Type::boolean,Function::big_zero);
        add("$big_one",{Type::big_integer},Type::boolean,Function::big_one);
        add("$big_even",{Type::big_integer},Type::boolean,Function::big_even);
        add("isqrt",{Type::big_integer},Type::big_integer,Function::isqrt);
        add("power",{Type::big_integer,Type::integer},Type::big_integer,Function::power);
        add("gcd",{Type::big_integer,Type::big_integer},Type::big_integer,Function::gcd);
        add("lcm",{Type::big_integer,Type::big_integer},Type::big_integer,Function::lcm);
        add("readfiletoend",{Type::string},Type::string,Function::files_read_to_end,"filesoperations");
        add("writestringtofile",{Type::string,Type::string},Type::unit,Function::files_write_string,"filesoperations");
        add("createserversocket",{Type::integer},Type::integer,Function::socket_server,"sockets");
        add("createclientsocket",{},Type::integer,Function::socket_client,"sockets");
        add("accept",{Type::integer},Type::integer,Function::socket_accept,"sockets");
        add("connect",{Type::integer,Type::string,Type::integer},Type::boolean,Function::socket_connect,"sockets");
        add("sendstring",{Type::integer,Type::string},Type::unit,Function::socket_send,"sockets");
        add("receivestring",{Type::integer,Type::string},Type::unit,Function::socket_receive,"sockets",1);
        add("closesocket",{Type::integer},Type::unit,Function::socket_close,"sockets");
        add("sendcommand",{Type::string},Type::unit,Function::send_command,"clientserver");
        add("sendcommandandreceiveanswer",{Type::string},Type::string,Function::request_command,"clientserver");
        add("evalint",{Type::string},Type::integer,Function::eval_int,"utils");
        add("evalreal",{Type::string},Type::real,Function::eval_real,"utils");
        add("evalbool",{Type::string},Type::boolean,Function::eval_boolean,"utils");
        add("evalstr",{Type::string},Type::string,Function::eval_string,"utils");
        add("showmessage",{Type::string},Type::unit,Function::show_message,"utils");
        add("showmessage",{Type::string,Type::string},Type::unit,Function::show_message,"utils");
        for(const auto name:{"$graph_line","$graph_arrow","$graph_rectangle","$graph_ellipse"})
            add(name,{Type::real,Type::real,Type::real,Type::real,Type::int64,Type::integer},
                Type::unit,Function::graph_wpf,"graphwpf");
        for(const auto name:{"$graph_arc","$graph_sector"})
            add(name,{Type::real,Type::real,Type::real,Type::real,Type::real,Type::int64,Type::integer},
                Type::unit,Function::graph_wpf,"graphwpf");
        for(const auto name:{"$graph_image_width","$graph_image_height"})
            add(name,{Type::string},Type::integer,Function::graph_wpf,"graphwpf");
        add("$graph_draw_image",{Type::real,Type::real,Type::real,Type::real,Type::string,Type::boolean},
            Type::unit,Function::graph_wpf,"graphwpf");
        add("$graph_text_out",{Type::real,Type::real,Type::string,Type::int64,Type::integer,Type::real},
            Type::unit,Function::graph_wpf,"graphwpf");
        for(const auto name:{"$graph_draw_text","$graph_draw_rect_text"})
            add(name,{Type::real,Type::real,Type::real,Type::real,Type::string,Type::int64,Type::integer,Type::real},
                Type::unit,Function::graph_wpf,"graphwpf");
        for(const auto name:{"$graph_text_width","$graph_text_height"})
            add(name,{Type::string},Type::real,Function::graph_wpf,"graphwpf");
        add("$graph_math_coords",{Type::real,Type::real,Type::real,Type::boolean,Type::boolean},
            Type::unit,Function::graph_wpf,"graphwpf");
        add("$graph_standard_coords",{Type::real,Type::real,Type::real},
            Type::unit,Function::graph_wpf,"graphwpf");
        add("$graph_draw_grid",{},Type::unit,Function::graph_wpf,"graphwpf");
        for(const auto name:{"$graph_xmin","$graph_xmax","$graph_ymin","$graph_ymax"})
            add(name,{},Type::real,Function::graph_wpf,"graphwpf");
        add("$graph_pixel",{Type::real,Type::real,Type::int64},Type::unit,Function::graph_wpf,"graphwpf");
        add("$graph_resize",{Type::real,Type::real},Type::unit,Function::graph_wpf,"graphwpf");
        add("$graph_clear",{Type::int64},Type::unit,Function::graph_wpf,"graphwpf");
        add("$graph_save",{Type::string},Type::unit,Function::graph_wpf,"graphwpf");
        add("$graph_close",{},Type::unit,Function::graph_wpf,"graphwpf");
        add("$graph_color_channel",{Type::int64,Type::integer},Type::byte,Function::graph_wpf,"graphwpf");
        add("$graph_pen_motion",{Type::real,Type::real,Type::integer},Type::unit,Function::graph_wpf,"graphwpf");
        add("$graph_random_channel",{},Type::byte,Function::graph_wpf,"graphwpf");
        add("$graph3d_dimension",{Type::real},Type::real,Function::graph_wpf,"graph3d");
        add("$graph_rect_dimension",{Type::real},Type::real,Function::graph_wpf,"graphwpf");
        add("$graph3d_length",{Type::real,Type::real,Type::real},Type::real,Function::graph_wpf,"graph3d");
        add("$graph3d_length_squared",{Type::real,Type::real,Type::real},Type::real,Function::graph_wpf,"graph3d");
        for(const auto name:{"$graph3d_dot","$graph3d_angle","$graph3d_distance"})
            add(name,{Type::real,Type::real,Type::real,Type::real,Type::real,Type::real},Type::real,Function::graph_wpf,"graph3d");
        add("$graph3d_cross_component",{Type::real,Type::real,Type::real,Type::real,Type::real,Type::real,Type::integer},
            Type::real,Function::graph_wpf,"graph3d");
        add("$graph3d_camera_component",{Type::integer,Type::integer},Type::real,Function::graph_wpf,"graph3d");
        add("$graph3d_camera_set",{Type::real,Type::real,Type::real,Type::integer},Type::unit,Function::graph_wpf,"graph3d");
        add("$graph3d_camera_distance",{},Type::real,Function::graph_wpf,"graph3d");
        add("$graph3d_camera_set_distance",{Type::real},Type::unit,Function::graph_wpf,"graph3d");
        add("$graph3d_camera_move",{Type::real,Type::real,Type::real},Type::unit,Function::graph_wpf,"graph3d");
        add("$graph3d_camera_rotate",{Type::real,Type::real,Type::real,Type::real},Type::unit,Function::graph_wpf,"graph3d");
        add("$graph3d_background",{},Type::int64,Function::graph_wpf,"graph3d");
        add("$graph3d_set_background",{Type::int64},Type::unit,Function::graph_wpf,"graph3d");
        add("$graph3d_hide_guides",{},Type::unit,Function::graph_wpf,"graph3d");
        add("$graph3d_save",{Type::string},Type::unit,Function::graph_wpf,"graph3d");
        for(const auto name:{"$graph3d_add_box","$graph3d_add_ellipsoid"})
            add(name,{Type::real,Type::real,Type::real,Type::real,Type::real,Type::real,Type::int64},
                Type::int64,Function::graph_wpf,"graph3d");
        add("$graph3d_add_cone",{Type::real,Type::real,Type::real,Type::real,Type::real,Type::real,Type::boolean,Type::int64},
            Type::int64,Function::graph_wpf,"graph3d");
        add("$graph3d_add_triangle",{Type::real,Type::real,Type::real,Type::real,Type::real,Type::real,
            Type::real,Type::real,Type::real,Type::int64},Type::int64,Function::graph_wpf,"graph3d");
        add("$graph3d_triangle_component",{Type::int64,Type::integer,Type::integer},Type::real,Function::graph_wpf,"graph3d");
        add("$graph3d_set_triangle_point",{Type::int64,Type::integer,Type::real,Type::real,Type::real},
            Type::unit,Function::graph_wpf,"graph3d");
        add("$graph3d_set_triangle_points",{Type::int64,Type::real,Type::real,Type::real,Type::real,Type::real,Type::real,
            Type::real,Type::real,Type::real},Type::unit,Function::graph_wpf,"graph3d");
        add("$graph3d_solid_position",{Type::int64,Type::integer},Type::real,Function::graph_wpf,"graph3d");
        add("$graph3d_solid_visible",{Type::int64},Type::boolean,Function::graph_wpf,"graph3d");
        add("$graph3d_move_solid",{Type::int64,Type::real,Type::real,Type::real,Type::boolean},
            Type::unit,Function::graph_wpf,"graph3d");
        add("$graph3d_show_solid",{Type::int64,Type::boolean},Type::unit,Function::graph_wpf,"graph3d");
        add("$graph3d_cone_measure",{Type::int64,Type::integer},Type::real,Function::graph_wpf,"graph3d");
        add("$graph3d_set_cone_measure",{Type::int64,Type::integer,Type::real},Type::unit,Function::graph_wpf,"graph3d");
        add("$graph3d_top_cap",{Type::int64},Type::boolean,Function::graph_wpf,"graph3d");
        add("$graph3d_set_top_cap",{Type::int64,Type::boolean},Type::unit,Function::graph_wpf,"graph3d");
        add("$graph3d_rotate_solid",{Type::int64,Type::real,Type::real,Type::real,Type::real},
            Type::unit,Function::graph_wpf,"graph3d");
        add("$graph3d_rotate_at",{Type::int64,Type::real,Type::real,Type::real,Type::real,Type::real,Type::real,Type::real},
            Type::unit,Function::graph_wpf,"graph3d");
        add("$graph3d_local_axis",{Type::int64,Type::integer,Type::integer},Type::real,Function::graph_wpf,"graph3d");
        add("$graph3d_scale_solid",{Type::int64,Type::real},Type::unit,Function::graph_wpf,"graph3d");
        add("$graph3d_move_local",{Type::int64,Type::real,Type::real,Type::real},Type::unit,Function::graph_wpf,"graph3d");
        add("$graph3d_set_component",{Type::int64,Type::integer,Type::real},Type::unit,Function::graph_wpf,"graph3d");
        add("$plot_title",{Type::int64,Type::string},Type::unit,Function::graph_wpf,"plotwpf");
        add("$plot_range",{Type::int64,Type::real,Type::real,Type::real,Type::real},Type::unit,Function::graph_wpf,"plotwpf");
        add("$plot_series_ref",{Type::int64,Type::integer},Type::unit,Function::graph_wpf,"plotwpf");
        add("$plot_series_color",{Type::int64,Type::integer},Type::int64,Function::graph_wpf,"plotwpf");
        add("$plot_set_color",{Type::int64,Type::integer,Type::int64},Type::unit,Function::graph_wpf,"plotwpf");
        add("$plot_set_thickness",{Type::int64,Type::integer,Type::real},Type::unit,Function::graph_wpf,"plotwpf");
        add("$plot_set_marker",{Type::int64,Type::integer,Type::integer},Type::unit,Function::graph_wpf,"plotwpf");
        add("$plot_grid_create",{Type::integer,Type::integer,Type::integer},Type::int64,Function::graph_wpf,"plotwpf");
        add("$plot_grid_rows",{Type::int64},Type::integer,Function::graph_wpf,"plotwpf");
        add("$plot_grid_columns",{Type::int64},Type::integer,Function::graph_wpf,"plotwpf");
        add("$plot_grid_margin",{Type::int64},Type::real,Function::graph_wpf,"plotwpf");
        add("$plot_grid_set_rows",{Type::int64,Type::integer},Type::unit,Function::graph_wpf,"plotwpf");
        add("$plot_grid_set_columns",{Type::int64,Type::integer},Type::unit,Function::graph_wpf,"plotwpf");
        add("$plot_grid_set_margin",{Type::int64,Type::real},Type::unit,Function::graph_wpf,"plotwpf");
        add("$turtle_init",{},Type::unit,Function::graph_wpf,"turtlewpf");
        for(const auto& command:turtle_calls){
            if(!command.builtin.starts_with("$turtle_") || command.name=="turnright")continue;
            if(command.count==0)add(command.builtin,{},Type::unit,Function::graph_wpf,"turtlewpf");
            if(command.count==1)add(command.builtin,{command.parameters[0]},Type::unit,Function::graph_wpf,"turtlewpf");
            if(command.count==2)add(command.builtin,{command.parameters[0],command.parameters[1]},Type::unit,Function::graph_wpf,"turtlewpf");
        }
        for(const auto& member:graph_style_members){
            if(!member.getter.empty())add(member.getter,{},member.storage,Function::graph_wpf,"graphwpf");
            if(!member.setter.empty())add(member.setter,{member.storage},Type::unit,Function::graph_wpf,"graphwpf");
        }
        for (const auto& [name,function]:{std::pair<std::string_view,Function>{"bin",Function::school_bin},{"oct",Function::school_oct},{"hex",Function::school_hex}})
            add(name,{Type::int64},Type::string,function,"school");
        add("dec",{Type::string,Type::integer},Type::int64,Function::school_dec,"school");
        add("decbig",{Type::string,Type::integer},Type::big_integer,Function::school_dec_big,"school");
        for (const auto& [name,function]:{std::pair<std::string_view,Function>{"bin",Function::school_bin},{"oct",Function::school_oct},{"hex",Function::school_hex}})
            add(name,{Type::big_integer},Type::string,function,"school");
        add("tobase",{Type::int64,Type::integer},Type::string,Function::school_to_base,"school");
        add("tobase",{Type::big_integer,Type::integer},Type::string,Function::school_to_base,"school");
        add("tobase",{Type::string,Type::integer},Type::string,Function::school_to_base,"school");
        add("perfectsquare",{Type::int64},Type::int64,Function::school_perfect_square,"school");
        for (auto type:{Type::integer,Type::int64}) add("isprime",{type},Type::boolean,Function::school_is_prime,"school");
        add("imp",{Type::boolean,Type::boolean},Type::boolean,Function::school_imp,"school");
        add("нод",{Type::int64,Type::int64},Type::int64,Function::school_gcd_alias,"school");
        add("нок",{Type::int64,Type::int64},Type::int64,Function::school_lcm_alias,"school");
        add("replacemany",{Type::string,Type::string,Type::string},Type::string,Function::school_replace_many,"school");
        add("translate",{Type::string,Type::string,Type::string},Type::string,Function::school_translate,"school");
        for (auto type:{Type::int64,Type::big_integer}) for (unsigned count=1;count<=3;++count) {
            std::vector<Type> parameters{type}; if (count>1) parameters.push_back(Type::integer); if (count>2) parameters.push_back(Type::string);
            add("binformat",std::move(parameters),Type::string,Function::school_bin_format,"school");
        }
        for (const auto& [name,function]:{std::pair<std::string_view,Function>{"sindegrees",Function::school_sin_degrees},{"cosdegrees",Function::school_cos_degrees},{"tandegrees",Function::school_tan_degrees}})
            add(name,{Type::real},Type::real,function,"school");
        add("paramcount",{},Type::integer,Function::command_line_count);
        add("paramstr",{Type::integer},Type::string,Function::command_line_parameter);
        add("getexefilename",{},Type::string,Function::executable_name);
        add("pascalabcversion",{},Type::string,Function::pascal_version);
        add("typetotypename",{Type::type_descriptor},Type::string,Function::reflected_type_name);
        add("containsreferencetypes",{Type::type_descriptor},Type::boolean,Function::contains_reference_types,"pabcextensions");
        for(auto type:{Type::integer,Type::string}){
            add("diskfree",{type},Type::int64,Function::disk_free);add("disksize",{type},Type::int64,Function::disk_size);
        }
        add("randomize",{},Type::unit,Function::random_reset);
        add("randomize",{Type::integer},Type::unit,Function::random_reset);
        add("setrandomseed",{Type::integer},Type::unit,Function::random_reset);
        struct ConsoleEntry { std::string_view read, readln; Type type; };
        for (auto [read,readln,type]:{ConsoleEntry{"readinteger","readlninteger",Type::integer},
            {"readint64","readlnint64",Type::int64},{"readbiginteger","readlnbiginteger",Type::big_integer},{"readreal","readlnreal",Type::real},
            {"readboolean","readlnboolean",Type::boolean},{"readchar","readlnchar",Type::character},
            {"readstring","readlnstring",Type::string}}) {
            for (auto prompt:{false,true}) {
                const auto parameters=prompt ? std::vector<Type>{Type::string} : std::vector<Type>{};
                add(read,parameters,type,type==Type::string ? Function::console_line : Function::console_read);
                add(readln,parameters,type,type==Type::string ? Function::console_line : Function::console_readln);
            }
        }
        add("readlexem",{},Type::string,Function::console_token);
        for(auto [read,readln,type]:{ConsoleEntry{"ri","rlni",Type::integer},
            {"ri64","rlni64",Type::int64},{"rbi","rlnbi",Type::big_integer},{"rr","rlnr",Type::real},
            {"rc","rlnc",Type::character},{"rs","rlns",Type::string}}){
            add(read,{},type,type==Type::string ? Function::console_line : Function::console_read,"sf");
            add(readln,{},type,type==Type::string ? Function::console_line : Function::console_readln,"sf");
        }
        add("rl",{},Type::string,Function::console_token,"sf");
        for(auto type:{Type::integer,Type::real}){
            add("remin",{type,type},Type::unit,Function::sf_remin,"sf",0);
            add("remax",{type,type},Type::unit,Function::sf_remax,"sf",0);
        }
        for (auto type:{Type::integer,Type::int64,Type::real,Type::boolean,Type::character,Type::string,Type::byte,Type::shortint,Type::smallint,Type::word,Type::longword,Type::uint64,Type::big_integer})
            add("formatvalue",{type,Type::integer},Type::string,Function::format_value);
        add("formatvalue",{Type::real,Type::integer,Type::integer},Type::string,Function::format_value);
        add("random",{},Type::real,Function::random_real);
        add("random",{Type::integer},Type::integer,Function::random_integer);
        add("random",{Type::integer,Type::integer},Type::integer,Function::random_integer);
        add("random",{Type::real},Type::real,Function::random_real);
        add("random",{Type::real,Type::real},Type::real,Function::random_real);
        add("random",{Type::character,Type::character},Type::character,Function::random_char);
        add("randomreal",{Type::real,Type::real},Type::real,Function::random_rounded);
        add("randomreal",{Type::real,Type::real,Type::integer},Type::real,Function::random_rounded);
        add("atan2",{Type::real,Type::real},Type::real,Function::atan2);
        add("hypot",{Type::real,Type::real},Type::real,Function::hypot);
        add("lerp",{Type::real,Type::real,Type::real},Type::real,Function::lerp);
        add("remap",std::vector<Type>(5,Type::real),Type::real,Function::remap);
        add("gcd",{Type::integer,Type::integer},Type::integer,Function::gcd);
        add("gcd",{Type::int64,Type::int64},Type::int64,Function::gcd);
        add("lcm",{Type::int64,Type::int64},Type::int64,Function::lcm);
        for (auto type:{Type::byte,Type::shortint,Type::smallint,Type::word}) {
            add("abs",{type},type,Function::abs);
            add("sign",{type},Type::integer,Function::sign);
            add("min",{type,type},type,Function::minimum);
            add("max",{type,type},type,Function::maximum);
            if (type!=Type::word) add("sqr",{type},Type::integer,Function::sqr);
        }
        add("sqr",{Type::word},Type::uint64,Function::sqr);
        for (auto type:{Type::longword,Type::uint64}) {
            add("abs",{type},type,Function::abs);
            add("sqr",{type},Type::uint64,Function::sqr);
            add("sign",{type},Type::integer,Function::sign);
            for (std::size_t count=2;count<=4;++count) {
                add("min",std::vector<Type>(count,type),type,Function::minimum);
                add("max",std::vector<Type>(count,type),type,Function::maximum);
            }
        }
        for (auto type : {Type::integer, Type::int64, Type::real, Type::big_integer}) {
            add("abs", {type}, type, Function::abs);
            add("sqr", {type}, type == Type::integer ? Type::int64 : type, Function::sqr);
            add("sign", {type}, Type::integer, Function::sign);
            for (std::size_t count = 2; count <= 4; ++count) {
                // int64 also has the source's generic params-array overload.
                add("min", std::vector<Type>(count, type), type, Function::minimum);
                add("max", std::vector<Type>(count, type), type, Function::maximum);
            }
        }
        for (auto [name, function] : {
            std::pair{"sin", Function::sin}, {"sinh", Function::sinh}, {"cos", Function::cos},
            {"cosh", Function::cosh}, {"tan", Function::tan}, {"tanh", Function::tanh},
            {"arcsin", Function::arcsin}, {"arccos", Function::arccos}, {"arctan", Function::arctan},
            {"exp", Function::exp}, {"ln", Function::ln}, {"log", Function::ln},
            {"log2", Function::log2}, {"log10", Function::log10}, {"sqrt", Function::sqrt},
            {"cbrt", Function::cbrt}, {"int", Function::int_part}, {"frac", Function::frac},
            {"degtorad", Function::deg_to_rad}, {"radtodeg", Function::rad_to_deg}})
            add(name, {Type::real}, Type::real, function);
        for (auto [name, function] : {std::pair{"round", Function::round}, {"trunc", Function::trunc},
            {"floor", Function::floor}, {"ceil", Function::ceil}})
            add(name, {Type::real}, Type::integer, function);
        add("round", {Type::real, Type::integer}, Type::real, Function::round);
        add("isqrt", {Type::int64}, Type::int64, Function::isqrt);
        add("power", {Type::real, Type::integer}, Type::real, Function::power);
        add("power", {Type::real, Type::real}, Type::real, Function::power);
        add("logn", {Type::real, Type::real}, Type::real, Function::logn);
        add("length", {Type::string}, Type::integer, Function::length);
        add("stringofchar",{Type::character,Type::integer},Type::string,Function::string_of_char);
        add("$repeat",{Type::string,Type::integer},Type::string,Function::repeat_string);
        add("$repeat",{Type::integer,Type::string},Type::string,Function::repeat_string);
        add("todigit",{Type::character},Type::integer,Function::to_digit);
        for (const auto name:{"lowercase","lowcase","tolower"}) add(name,{Type::character},Type::character,Function::character_lower);
        for (const auto name:{"uppercase","upcase","toupper"}) add(name,{Type::character},Type::character,Function::character_upper);
        add("lowercase",{Type::string},Type::string,Function::string_lower);
        add("uppercase",{Type::string},Type::string,Function::string_upper);
        add("$string_lower",{Type::string},Type::string,Function::string_lower);
        add("$string_upper",{Type::string},Type::string,Function::string_upper);
        add("isletter",{Type::character},Type::boolean,Function::character_letter);
        add("isdigit",{Type::character},Type::boolean,Function::character_digit);
        add("islower",{Type::character},Type::boolean,Function::character_is_lower);
        add("isupper",{Type::character},Type::boolean,Function::character_is_upper);
        add("code",{Type::character},Type::integer,Function::character_code);
        add("$string_length",{Type::string},Type::integer,Function::string_length);
        for (auto name:{"chr","chrunicode","char"}) {
            add(name,{Type::word},Type::character,Function::character);
            add(name,{Type::integer},Type::character,Function::character);
            add(name,{Type::int64},Type::character,Function::character);
            add(name,{Type::longword},Type::character,Function::character);
            add(name,{Type::uint64},Type::character,Function::character);
        }
        add("char",{Type::character},Type::character,Function::character);
        for (auto name:{"chrwindows","chransi"}) add(name,{Type::byte},Type::character,Function::windows_character);
        for (auto name:{"ordwindows","ordansi"}) add(name,{Type::character},Type::byte,Function::windows_ordinal);
        for (auto name:{"ord","ordunicode"}) add(name,{Type::character},Type::word,Function::ordinal);
        for (auto type:{Type::integer,Type::int64,Type::word,Type::byte,Type::shortint,Type::smallint,Type::longword,Type::uint64}) add("ord",{type},type,Function::ordinal);
        add("ord",{Type::boolean},Type::integer,Function::ordinal);
        for (auto target:{Type::word,Type::byte,Type::shortint,Type::smallint,Type::integer,Type::int64,Type::longword,Type::uint64})
            for (auto source:{Type::integer,Type::int64,Type::word,Type::character,Type::byte,Type::shortint,Type::smallint,Type::longword,Type::uint64})
                add(type_name(target),{source},target,Function::integer_cast);
        for(auto target:{Type::word,Type::byte,Type::shortint,Type::smallint,Type::integer,Type::int64,Type::longword,Type::uint64})
            for(auto source:{Type::single,Type::real})add(type_name(target),{source},target,Function::integer_cast);
        add("abs",{Type::single},Type::single,Function::abs);
        for(std::size_t count=2;count<=4;++count){add("min",std::vector<Type>(count,Type::single),Type::single,Function::minimum);add("max",std::vector<Type>(count,Type::single),Type::single,Function::maximum);}
        for (auto type:{Type::integer,Type::int64,Type::word,Type::character,Type::boolean,Type::byte,Type::shortint,Type::smallint,Type::longword,Type::uint64}) {
            add("succ",{type},type,Function::successor);
            add("pred",{type},type,Function::predecessor);
        }
        add("copy", {Type::string, Type::integer, Type::integer}, Type::string, Function::copy);
        for (auto name : {"pos", "posex", "lastpos"}) {
            const auto function = std::string_view(name) == "lastpos" ? Function::last_pos : Function::pos;
            add(name, {Type::string, Type::string}, Type::integer, function);
            add(name, {Type::string, Type::string, Type::integer}, Type::integer, function);
        }
        add("concat", {Type::string, Type::string}, Type::string, Function::concat);
        for (auto [name, function] : {std::pair{"trim", Function::trim}, {"trimleft", Function::trim_left},
            {"trimright", Function::trim_right}, {"reversestring", Function::reverse_string}})
            add(name, {Type::string}, Type::string, function);
        add("leftstr", {Type::string, Type::integer}, Type::string, Function::left_str);
        add("rightstr", {Type::string, Type::integer}, Type::string, Function::right_str);
        add("reversestring", {Type::string, Type::integer, Type::integer}, Type::string, Function::reverse_string);
        add("comparestr", {Type::string, Type::string}, Type::integer, Function::compare_str);
        add("inttostr", {Type::integer}, Type::string, Function::int_to_str);
        add("inttostr", {Type::int64}, Type::string, Function::int_to_str);
        add("strtoint", {Type::string}, Type::integer, Function::str_to_int);
        add("tointeger", {Type::string}, Type::integer, Function::str_to_int);
        add("tointeger", {Type::string,Type::integer}, Type::integer, Function::to_integer_default);
        add("toreal", {Type::string}, Type::real, Function::parse_real);
        add("toreal", {Type::string,Type::string}, Type::real, Function::parse_real);
        add("toreal", {Type::string,Type::real}, Type::real, Function::to_real_default);
        add("isinteger", {Type::string}, Type::boolean, Function::is_integer);
        add("isreal", {Type::string}, Type::boolean, Function::is_real);
        add("strtoint64", {Type::string}, Type::int64, Function::str_to_int64);
        for (auto name : {"strtoreal", "strtofloat"}) {
            add(name, {Type::string}, Type::real, Function::str_to_real);
            add(name, {Type::string, Type::string}, Type::real, Function::str_to_real);
        }
        add("floattostr", {Type::real}, Type::string, Function::float_to_str);
        // Compiler-only value operations: the frontend checks the var argument,
        // then stores the resulting string after the call completes successfully.
        add("$setlength", {Type::string, Type::integer}, Type::string, Function::resize_string);
        add("$insert", {Type::string, Type::string, Type::integer}, Type::string, Function::insert_string);
        add("$delete", {Type::string, Type::integer, Type::integer}, Type::string, Function::delete_string);
        add("clipshortstring", {Type::string, Type::integer}, Type::string, Function::clip_short_string);
        add("getcharinshortstring", {Type::string, Type::integer, Type::integer}, Type::character, Function::get_short_string_char);
        add("setcharinshortstring", {Type::string, Type::integer, Type::integer, Type::character}, Type::string, Function::set_short_string_char);
        add("$setlengthforshortstring", {Type::string, Type::integer, Type::integer}, Type::string, Function::resize_short_string);
        add("$insertinshortstring", {Type::string, Type::string, Type::integer, Type::integer}, Type::string, Function::insert_short_string);
        add("$readshortstring", {Type::string, Type::integer}, Type::string, Function::read_short_string);
        add("$readshortstringfromfile", {Type::text_file, Type::string, Type::integer}, Type::string, Function::read_short_string_from_file);
        for (auto [name,function]:{std::pair{"$string_padleft",Function::string_pad_left},{"$string_padright",Function::string_pad_right}}) {
            add(name,{Type::string,Type::integer},Type::string,function);
            add(name,{Type::string,Type::integer,Type::character},Type::string,function);
        }
        for (auto [name,function]:{std::pair{"$string_substring",Function::string_substring},{"$string_remove",Function::string_remove_at}}) {
            add(name,{Type::string,Type::integer},Type::string,function);
            add(name,{Type::string,Type::integer,Type::integer},Type::string,function);
        }
        add("$string_insert",{Type::string,Type::integer,Type::string},Type::string,Function::string_insert_at);
        add("readalltext", {Type::string}, Type::string, Function::read_all_text);
        add("writealltext", {Type::string, Type::string}, Type::unit, Function::write_all_text);
        add("fileexists", {Type::string}, Type::boolean, Function::file_exists);
        add("getdir", {}, Type::string, Function::get_dir);
        add("getcurrentdir", {}, Type::string, Function::get_dir);
        add("chdir", {Type::string}, Type::unit, Function::change_dir);
        add("mkdir", {Type::string}, Type::unit, Function::make_dir);
        add("rmdir", {Type::string}, Type::unit, Function::remove_dir);
        add("createdir", {Type::string}, Type::boolean, Function::create_dir);
        add("removedir", {Type::string}, Type::boolean, Function::try_remove_dir);
        add("deletefile", {Type::string}, Type::boolean, Function::delete_file);
        add("setcurrentdir", {Type::string}, Type::boolean, Function::set_current_dir);
        add("changefilenameextension", {Type::string,Type::string}, Type::string, Function::change_extension);
        for(const auto& [name,function]:{std::pair{"extractfilename",Function::extract_file_name},{"extractfileext",Function::extract_file_ext},
            {"extractfilepath",Function::extract_file_path},{"extractfiledir",Function::extract_file_dir},{"extractfiledrive",Function::extract_file_drive},{"expandfilename",Function::expand_file_name}})
            add(name,{Type::string},Type::string,function);
        add("renamefile", {Type::string,Type::string}, Type::boolean, Function::rename_file);
        add("renamedirectory", {Type::string,Type::string}, Type::boolean, Function::rename_directory);
        for (auto name:{"assign","assignfile"}) add(name,{Type::text_file,Type::string},Type::unit,Function::text_assign);
        for (auto [name,function]:{std::pair{"reset",Function::text_reset},{"rewrite",Function::text_rewrite},{"append",Function::text_append}}) {
            add(name,{Type::text_file},Type::unit,function);
            add(name,{Type::text_file,Type::string},Type::unit,function);
        }
        for (auto name:{"close","closefile"}) add(name,{Type::text_file},Type::unit,Function::text_close);
        add("flush",{Type::text_file},Type::unit,Function::text_flush);
        for (auto [name,function]:{std::pair{"eof",Function::text_eof},{"eoln",Function::text_eoln},
            {"seekeof",Function::text_seek_eof},{"seekeoln",Function::text_seek_eoln}}) add(name,{Type::text_file},Type::boolean,function);
        for (auto [name,function]:{std::pair{"openread",Function::text_open_read},{"openwrite",Function::text_open_write},
            {"openappend",Function::text_open_append}}) add(name,{Type::string},Type::text_file,function);
        for (auto [name,type]:{std::pair{"readinteger",Type::integer},{"readint64",Type::int64},{"readbiginteger",Type::big_integer},{"readreal",Type::real},{"readboolean",Type::boolean},{"readchar",Type::character}})
            add(name,{Type::text_file},type,Function::text_read);
        for (auto [name,type]:{std::pair{"readlninteger",Type::integer},{"readlnint64",Type::int64},{"readlnbiginteger",Type::big_integer},{"readlnreal",Type::real},
            {"readlnboolean",Type::boolean},{"readlnchar",Type::character},{"readstring",Type::string},{"readlnstring",Type::string}}) add(name,{Type::text_file},type,Function::text_read_line);
        add("readlexem",{Type::text_file},Type::string,Function::text_read_word);
        add("erase",{Type::text_file},Type::unit,Function::text_erase);
        add("rename",{Type::text_file,Type::string},Type::unit,Function::text_rename);
        // Internal signatures are shared by Text member calls and bytecode verification.
        add("$text_skip_line",{Type::text_file},Type::unit,Function::text_skip_line);
        add("$text_name",{Type::text_file},Type::string,Function::text_name);
        add("$text_full_name",{Type::text_file},Type::string,Function::text_full_name);
        add("$text_read_end",{Type::text_file},Type::string,Function::text_read_end);
        for (auto target:{Type::word,Type::byte,Type::shortint,Type::smallint,Type::integer,Type::int64,Type::longword,Type::uint64}) {
            add(type_name(target),{Type::boolean},target,Function::integer_cast);
            for (auto source:{Type::word,Type::byte,Type::shortint,Type::smallint,Type::integer,Type::int64,Type::longword,Type::uint64})
                add("$subrange_integer_cast",{source},target,Function::subrange_integer_cast);
        }
        add("$array_extrema_bounds",{Type::integer,Type::integer},Type::unit,Function::array_extrema_bounds);
        add("$list_extrema_bounds",{Type::integer,Type::integer},Type::unit,Function::array_extrema_bounds);
        add("$nil_sequence_predicate",{},Type::unit,Function::nil_sequence_source);
        add("$nil_sequence_function",{},Type::unit,Function::nil_sequence_source);
        add("$nil_result_selector",{},Type::unit,Function::nil_sequence_source);
        add("$empty_sequence",{},Type::unit,Function::empty_sequence);
        add("$min_params_count",{Type::integer},Type::unit,Function::minmax_params_count);
        add("$max_params_count",{Type::integer},Type::unit,Function::minmax_params_count);
        add("$system_tick_count",{},Type::integer,Function::system_tick_count);
        add("resolverandomseed",{Type::integer,Type::boolean},Type::integer,Function::resolve_random_seed,"mlutilsabc",1);
        add("$vector_length",{Type::integer},Type::integer,Function::vector_length);
        add("$vector_values_nil",{},Type::unit,Function::vector_values_nil);
        add("$vector_format_value",{Type::real,Type::string},Type::string,Function::vector_format_value);
        add("$ml_label_integer",{Type::real},Type::integer,Function::ml_label_integer);
        add("$ml_vector_nil",{Type::string},Type::unit,Function::ml_vector_nil);
        add("$ml_vector_lengths",{Type::integer,Type::integer},Type::unit,Function::ml_vector_lengths);
        add("$vector_integer_value",{Type::real,Type::integer},Type::integer,Function::vector_integer_value);
        add("$vector_slice_range",{Type::integer,Type::integer,Type::integer},Type::unit,Function::vector_slice_range);
        add("$vector_nonempty",{Type::integer},Type::unit,Function::vector_nonempty);
        add("$vector_operator_lengths",{Type::integer,Type::integer},Type::unit,Function::vector_operator_lengths);
        add("$vector_divisor",{Type::real},Type::unit,Function::vector_divisor);
        add("$matrix_size",{Type::integer,Type::integer},Type::unit,Function::matrix_size);
        add("$matrix_rows_empty",{},Type::unit,Function::matrix_rows_empty);
        add("$matrix_vector_nil",{},Type::unit,Function::matrix_vector_nil);
        add("$matrix_rows_match",{Type::integer,Type::integer},Type::unit,Function::matrix_rows_match);
        add("$matrix_axis_index",{Type::integer,Type::integer,Type::boolean},Type::unit,Function::matrix_axis_index);
        add("$matrix_row_slice_range",{Type::integer,Type::integer,Type::integer},Type::unit,Function::matrix_row_slice_range);
        add("$matrix_same_size",{Type::integer,Type::integer,Type::integer,Type::integer},Type::unit,Function::matrix_dimensions);
        add("$matrix_product_size",{Type::integer,Type::integer,Type::integer,Type::integer},Type::unit,Function::matrix_dimensions);
        add("$matrix_vector_size",{Type::integer,Type::integer,Type::integer},Type::unit,Function::matrix_dimensions);
        add("$matrix_nonempty_rows",{Type::integer},Type::unit,Function::matrix_nonempty_rows);
        add("$matrix_square",{Type::integer,Type::integer},Type::unit,Function::matrix_square);
        add("$matrix_argument_nil",{Type::string},Type::unit,Function::matrix_argument_nil);
        add("$matrix_eigen_finite",{Type::real,Type::integer,Type::integer},Type::unit,Function::matrix_eigen_finite);
        add("$matrix_eigen_tol_error",{},Type::unit,Function::matrix_eigen_argument);
        add("$matrix_eigen_iter_error",{},Type::unit,Function::matrix_eigen_argument);
        add("$matrix_eigen_symmetric_error",{},Type::unit,Function::matrix_eigen_argument);
        add("$matrix_eigen_convergence_error",{Type::integer,Type::real,Type::real},Type::unit,Function::matrix_eigen_convergence);
        add("$matrix_pca_k_error",{},Type::unit,Function::matrix_pca_argument);
        add("$matrix_pca_features_error",{},Type::unit,Function::matrix_pca_argument);
        add("$matrix_pca_samples_error",{},Type::unit,Function::matrix_pca_argument);
        add("$matrix_pca_iterations",{Type::integer},Type::integer,Function::matrix_pca_iterations);
        add("$matrix_solver_lengths",{Type::integer,Type::integer},Type::unit,Function::matrix_solver_lengths);
        add("$matrix_solver_not_spd",{},Type::unit,Function::matrix_solver_not_spd);
        add("$matrix_cholesky_not_spd",{},Type::unit,Function::matrix_solver_not_spd);
        add("$matrix_cholesky_square",{Type::integer,Type::integer},Type::unit,Function::matrix_cholesky_square);
        add("$matrix_solver_singular",{},Type::unit,Function::matrix_solver_singular);
        add("$matrix_solver_lambda",{},Type::unit,Function::matrix_solver_argument);
        add("$matrix_qr_shape",{},Type::unit,Function::matrix_solver_argument);
        add("$matrix_qr_singular",{},Type::unit,Function::matrix_solver_argument);
        add("$metrics_nil",{Type::integer},Type::unit,Function::metrics_argument);
        add("$metrics_empty",{Type::string},Type::unit,Function::metrics_argument);
        add("$metrics_finite",{Type::real,Type::integer,Type::integer},Type::unit,Function::metrics_argument);
        add("$metrics_mape_finite",{Type::real,Type::integer},Type::unit,Function::metrics_argument);
        add("$metrics_mape_zero",{},Type::unit,Function::metrics_argument);
        add("$metrics_label",{Type::real},Type::unit,Function::metrics_argument);
        add("$metrics_probability",{Type::real},Type::unit,Function::metrics_argument);
        add("$metrics_roc_classes",{},Type::unit,Function::metrics_argument);
        add("$metrics_binary_only",{},Type::unit,Function::metrics_argument);
        add("$metrics_silhouette_clusters",{},Type::unit,Function::metrics_argument);
        add("$metrics_ch_clusters",{},Type::unit,Function::metrics_argument);
        add("$metrics_ch_n",{},Type::unit,Function::metrics_argument);
        add("$metrics_ch_result",{},Type::unit,Function::metrics_argument);
        add("$metrics_class_range",{Type::integer},Type::unit,Function::metrics_argument);
        add("$metrics_names_size",{Type::integer,Type::integer},Type::unit,Function::metrics_argument);
        add("$graph2d_angle",{Type::real,Type::real},Type::real,Function::graph_wpf,"graphwpf");
        add("$graph2d_parse_coordinate",{Type::string,Type::integer},Type::real,Function::graph_wpf,"graphwpf");
        add("$string_replace",{Type::string,Type::string,Type::string},Type::string,Function::string_replace);
        add("$string_replace",{Type::string,Type::character,Type::character},Type::string,Function::string_replace);
        add("$string_replace_target",{Type::string},Type::string,Function::string_replace);
        add("$drawing_color_argb",{Type::byte,Type::byte,Type::byte,Type::byte},Type::integer,Function::drawing_color);
        add("$drawing_color_name",{Type::byte,Type::byte,Type::byte,Type::byte,Type::integer,Type::string},Type::string,Function::drawing_color);
        add("$drawing_color_channel",{Type::integer,Type::integer},Type::byte,Function::drawing_color);
        for(const auto name:{"$graphabc_width","$graphabc_height","$graphabc_screen_width","$graphabc_screen_height"})
            add(name,{},Type::integer,Function::graph_abc);
        add("$graphabc_caption",{},Type::string,Function::graph_abc);
        add("$graphabc_set_pixel",{Type::integer,Type::integer,Type::integer},Type::unit,Function::graph_abc);
        add("$graphabc_get_pixel",{Type::integer,Type::integer},Type::integer,Function::graph_abc);
        add("$graphabc_clear",{Type::integer},Type::unit,Function::graph_abc);
        add("$graphabc_save",{Type::string},Type::unit,Function::graph_abc);
        add("$graphabc_close",{},Type::unit,Function::graph_abc);
        add("$graphabc_set_caption",{Type::string},Type::unit,Function::graph_abc);
        for(const auto name:{"$graphabc_pen_argb","$graphabc_pen_flags","$graphabc_pen_x","$graphabc_pen_y"})add(name,{},Type::integer,Function::graph_abc);
        add("$graphabc_pen_name",{},Type::string,Function::graph_abc);
        add("$graphabc_pen_width",{},Type::real,Function::graph_abc);
        add("$graphabc_smoothing",{},Type::boolean,Function::graph_abc);
        add("$graphabc_set_pen_color",{Type::integer,Type::integer,Type::string},Type::unit,Function::graph_abc);
        add("$graphabc_set_pen_width",{Type::integer},Type::unit,Function::graph_abc);
        add("$graphabc_set_smoothing",{Type::boolean},Type::unit,Function::graph_abc);
        for(const auto name:{"$graphabc_move_to","$graphabc_move_rel"})add(name,{Type::integer,Type::integer},Type::unit,Function::graph_abc);
        for(const auto name:{"$graphabc_line_to_pen","$graphabc_line_rel_pen"})add(name,{Type::integer,Type::integer},Type::unit,Function::graph_abc);
        for(const auto name:{"$graphabc_line_to_color","$graphabc_line_rel_color"})add(name,{Type::integer,Type::integer,Type::integer},Type::unit,Function::graph_abc);
        add("$graphabc_line_pen",{Type::integer,Type::integer,Type::integer,Type::integer},Type::unit,Function::graph_abc);
        add("$graphabc_line_color",{Type::integer,Type::integer,Type::integer,Type::integer,Type::integer},Type::unit,Function::graph_abc);
        add("$graphabc_draw_rectangle",{Type::integer,Type::integer,Type::integer,Type::integer},Type::unit,Function::graph_abc);
        add("$graphabc_draw_ellipse",{Type::integer,Type::integer,Type::integer,Type::integer},Type::unit,Function::graph_abc);
        add("$graphabc_draw_circle",{Type::integer,Type::integer,Type::integer},Type::unit,Function::graph_abc);
        for(const auto name:{"$graphabc_brush_argb","$graphabc_brush_flags"})add(name,{},Type::integer,Function::graph_abc);
        add("$graphabc_brush_name",{},Type::string,Function::graph_abc);
        add("$graphabc_set_brush_color",{Type::integer,Type::integer,Type::string},Type::unit,Function::graph_abc);
        for(const auto name:{"$graphabc_fill_rectangle","$graphabc_fill_ellipse"})
            add(name,{Type::integer,Type::integer,Type::integer,Type::integer},Type::unit,Function::graph_abc);
        add("$graphabc_fill_circle",{Type::integer,Type::integer,Type::integer},Type::unit,Function::graph_abc);
        for(const auto name:{"$graphabc_rectangle","$graphabc_ellipse"})
            add(name,{Type::integer,Type::integer,Type::integer,Type::integer},Type::unit,Function::graph_abc);
        add("$graphabc_circle",{Type::integer,Type::integer,Type::integer},Type::unit,Function::graph_abc);
        for(const auto name:{"$graphabc_arc","$graphabc_fill_pie","$graphabc_draw_pie","$graphabc_pie"})
            add(name,{Type::integer,Type::integer,Type::integer,Type::integer,Type::integer},Type::unit,Function::graph_abc);
        for(const auto name:{"$graphabc_draw_round_rect","$graphabc_fill_round_rect","$graphabc_round_rect"})
            add(name,{Type::integer,Type::integer,Type::integer,Type::integer,Type::integer,Type::integer},Type::unit,Function::graph_abc);
        add("$graphabc_flood_fill",{Type::integer,Type::integer,Type::integer},Type::unit,Function::graph_abc);
        add("$graphabc_resize",{Type::integer,Type::integer},Type::unit,Function::graph_abc);
        for(const auto name:{"$graphabc_center_x","$graphabc_center_y"})
            add(name,{},Type::integer,Function::graph_abc);
        for(const auto name:{"$graphabc_load","$graphabc_tile"})
            add(name,{Type::string},Type::unit,Function::graph_abc);
        for(const auto& action:graphabc_window_actions)
            add(action.builtin,{},Type::unit,Function::graph_abc);
        return entries;
    }();
    return catalog;
}

std::optional<Value> constant(std::string_view name,std::string_view unit) {
    if(unit.empty() || unit=="pabcextensions"){
        static constexpr std::pair<std::string_view,std::u16string_view> messages[]{
            {"bad_type_in_typed_file",u"Для типизированных файлов нельзя указывать тип элементов, являющийся ссылочным или содержащий ссылочные поля!!Typed file cannot contain elements that are references or contains fields-references"},
            {"parameter_step_must_be_not_equal_0",u"Параметр step не может быть равен 0!!The step parameter must be not equal to 0"},
            {"parameter_from_out_of_range",u"Параметр from за пределами диапазона!!The from parameter out of bounds"},
            {"parameter_to_out_of_range",u"Параметр to за пределами диапазона!!The to parameter out of bounds"},
            {"slice_size_and_right_value_size_must_be_equal",u"Размеры среза и присваиваемого выражения должны быть равны!!Slice size and assigned expression size must be equal"},
            {"out_of_type_range_in_set_assignment",u"Выход за границы типа множества!!Out of type range in set assignment"},
            {"out_of_type_range_in_set_operation",u"Выход за границы типа множества!!Out of type range in set operation"},
            {"out_of_type_range_in_arr_operation",u"Выход за границы типа массива!!Out of type range in array operation"}
        };
        for(const auto& [key,value]:messages)if(name==key)return std::u16string(value);
        if(unit=="pabcextensions")return {};
    }
    if (name=="maxbyte") return std::numeric_limits<std::uint8_t>::max();
    if (name=="maxshortint") return std::numeric_limits<std::int8_t>::max();
    if (name=="maxsmallint") return std::numeric_limits<std::int16_t>::max();
    if (name=="maxword") return std::numeric_limits<std::uint16_t>::max();
    if (name=="maxlongword") return std::numeric_limits<std::uint32_t>::max();
    if (name=="maxuint64") return std::numeric_limits<std::uint64_t>::max();
    if (name=="__is_system_module") return true;
    if (name=="end_of_line_symbol") return char16_t{10};
    if (name=="alldelimiters") return std::u16string(u" <>=^`|~$№§!\"#%&'()*,+-./:;?@[\\]_{}«­·»\t\n\r");
    if (name=="newline") return std::u16string(
#ifdef _WIN32
        u"\r\n"
#else
        u"\n"
#endif
    );
    if(name=="maxsingle")return std::numeric_limits<float>::max();
    if(name=="minsingle")return std::numeric_limits<float>::denorm_min();
    if (name == "pi") return std::numbers::pi;
    if (name == "e") return std::numbers::e;
    if (name == "maxint") return std::numeric_limits<std::int32_t>::max();
    if (name == "maxint64") return std::numeric_limits<std::int64_t>::max();
    if (name == "maxreal" || name == "maxdouble") return std::numeric_limits<double>::max();
    if (name == "minreal" || name == "mindouble") return std::numeric_limits<double>::denorm_min();
    return std::nullopt;
}

namespace {
// Linear-time ordinal UTF-16 search, including repetitive input up to the string limit.
std::size_t search(std::u16string_view pattern, std::u16string_view text, bool last) {
    std::vector<std::size_t> prefix(pattern.size());
    for (std::size_t i = 1, matched = 0; i < pattern.size(); ++i) {
        while (matched && pattern[i] != pattern[matched]) matched = prefix[matched - 1];
        if (pattern[i] == pattern[matched]) ++matched;
        prefix[i] = matched;
    }
    auto result = std::u16string_view::npos;
    for (std::size_t i = 0, matched = 0; i < text.size(); ++i) {
        while (matched && text[i] != pattern[matched]) matched = prefix[matched - 1];
        if (text[i] == pattern[matched]) ++matched;
        if (matched == pattern.size()) {
            result = i + 1 - matched;
            if (!last) return result;
            matched = prefix[matched - 1];
        }
    }
    return result;
}

double checked_real(double value, SourceLocation location) {
    if (std::isnan(value)) throw runtime_error(RuntimeError::math_domain, location);
    if (!std::isfinite(value)) throw runtime_error(RuntimeError::real_overflow, location);
    return value;
}
std::int32_t checked_integer(double value, SourceLocation location) {
    if (!std::isfinite(value) || value < std::numeric_limits<std::int32_t>::min()
        || value > std::numeric_limits<std::int32_t>::max())
        throw runtime_error(RuntimeError::integer_overflow, location);
    return static_cast<std::int32_t>(value);
}
// Do not depend on the host rounding mode. PascalABC.NET uses ties-to-even.
double round_even(double value) {
    const double lower = std::floor(value), fraction = value - lower;
    const double rounded = fraction > 0.5 || (fraction == 0.5 && std::fmod(lower, 2.0) != 0)
        ? lower + 1.0 : lower;
    return rounded == 0 ? std::copysign(0.0, value) : rounded;
}
double round_digits(double value, std::int32_t digits, SourceLocation location) {
    if (digits<0 || digits>15) throw runtime_error(RuntimeError::round_digits,location);
    static constexpr double scales[] = {1,10,100,1000,10000,100000,1000000,10000000,
        100000000,1000000000,10000000000,100000000000,1000000000000,10000000000000,
        100000000000000,1000000000000000};
    return std::abs(value)<1e16 ? round_even(value*scales[digits])/scales[digits] : value;
}
} // namespace

Value invoke(std::size_t id, std::span<const Value> arguments, SourceLocation location, Context& context) {
    auto& files=context.files; auto& random=context.random;
    const auto& signature = signatures()[id]; // Verified before execution.
    const auto function = signature.function;
    if(function==Function::metrics_argument){
        if(signature.name=="$metrics_class_range"){const auto value=std::to_string(std::get<std::int32_t>(arguments[0]));throw Error("E_RANGE",location,"Argument c is out of range: "+value,"Аргумент c имеет недопустимое значение: "+value);}
        if(signature.name=="$metrics_names_size"){const auto supplied=std::to_string(std::get<std::int32_t>(arguments[0])),classes=std::to_string(std::get<std::int32_t>(arguments[1]));throw Error("E_ARGUMENT",location,"Class names count ("+supplied+") does not match class count ("+classes+")","Число имён классов ("+supplied+") не совпадает с числом классов ("+classes+")");}
        if(signature.name=="$metrics_binary_only")throw Error("E_ML",location,"This metric is available only for binary classification","Метрика доступна только для бинарной классификации");
        if(signature.name=="$metrics_silhouette_clusters")throw Error("E_ARGUMENT",location,"Silhouette requires at least 2 clusters","Для вычисления Silhouette требуется минимум 2 кластера");
        if(signature.name=="$metrics_ch_clusters")throw Error("E_ARGUMENT",location,"Calinski–Harabasz requires at least 2 clusters","Для Calinski–Harabasz требуется минимум 2 кластера");
        if(signature.name=="$metrics_ch_n")throw Error("E_ARGUMENT",location,"Calinski–Harabasz requires n > k","Для Calinski–Harabasz требуется n > k");
        // The source final-result call supplies one argument to this two-slot
        // template; FormatSafe returns the original untranslated placeholders.
        if(signature.name=="$metrics_ch_result")throw Error("E_ARGUMENT",location,"Invalid value in {0} at index {1}","Некорректное значение {0} на позиции {1}");
        if(signature.name=="$metrics_roc_classes")throw Error("E_ARGUMENT",location,"Division by zero in ROC","Деление на ноль в ROC");
        if(signature.name=="$metrics_label" || signature.name=="$metrics_probability"){
            const auto value=to_utf8(format_vector_number(arguments[0],u"G",pabc_number_settings(context.values),location));
            if(signature.name=="$metrics_label")throw Error("E_ARGUMENT",location,"Invalid class label: "+value,"Некорректная метка класса: "+value);
            throw Error("E_ARGUMENT",location,"Probability out of range [0,1]: "+value,"Вероятность вне диапазона [0,1]: "+value);
        }
        if(signature.name=="$metrics_mape_zero")throw Error("E_ML",location,"All target values are zero — MAPE is undefined","Все значения целевой переменной равны нулю — MAPE не определена");
        if(signature.name=="$metrics_empty"){const auto name=to_utf8(std::get<std::u16string>(arguments[0]));throw Error("E_ARGUMENT",location,"Empty dataset for "+name,"Пустой набор данных для "+name);}
        const bool indexed=signature.name=="$metrics_finite",finite=indexed || signature.name=="$metrics_mape_finite";
        if(finite && std::isfinite(std::get<double>(arguments[0])))return std::int32_t{0};
        const auto role=std::get<std::int32_t>(arguments[finite ? 1 : 0]);
        const auto name=role==0 ? "yTrue" : role==2 ? "fpr" : role==3 ? "tpr" : role==4 ? "X" : role==5 ? "labels" : "yPred";
        if(!finite)throw Error("E_ARGUMENT",location,"Argument "+std::string(name)+" is null","Аргумент "+std::string(name)+" равен nil");
        if(!indexed)throw Error("E_ARGUMENT",location,"Argument "+std::string(name)+" contains NaN or Infinity","Аргумент "+std::string(name)+" содержит NaN или Infinity");
        const auto index=std::to_string(std::get<std::int32_t>(arguments[2]));
        throw Error("E_ARGUMENT",location,"Invalid value in "+std::string(name)+" at index "+index,"Некорректное значение "+std::string(role==4 ? "в " : "")+name+" на позиции "+index);
    }
    if(function==Function::matrix_solver_argument){
        if(signature.name=="$matrix_solver_lambda")throw Error("E_ARGUMENT",location,"Lambda parameter must be >= 0","Параметр lambda должен быть >= 0");
        if(signature.name=="$matrix_qr_shape")throw Error("E_ARGUMENT",location,"QR decomposition requires m >= n","Для QR-разложения требуется m >= n");
        throw Error("E_ARGUMENT",location,"Matrix is singular or ill-conditioned","Матрица вырождена или плохо обусловлена");
    }
    if(function==Function::matrix_solver_singular)throw Error("E_ML",location,"Matrix is singular","Матрица вырождена");
    if(function==Function::matrix_solver_lengths){const auto actual=std::get<std::int32_t>(arguments[0]),required=std::get<std::int32_t>(arguments[1]);if(actual!=required)throw Error("E_ML_DIMENSION",location,"Vector size mismatch: "+std::to_string(actual)+" and "+std::to_string(required),"Несоответствие длины вектора: "+std::to_string(actual)+" и "+std::to_string(required));return std::int32_t{0};}
    if(function==Function::matrix_solver_not_spd){
        // Keep the untranslated source payload in the compatibility reference;
        // native diagnostics have separate English and Russian messages.
        throw Error("E_ML_NOT_SPD",location,"Matrix is not SPD","Матрица не является положительно определённой (SPD)");
    }
    if(function==Function::matrix_cholesky_square){if(std::get<std::int32_t>(arguments[0])!=std::get<std::int32_t>(arguments[1]))throw Error("E_ARGUMENT",location,"Matrix must be square for Cholesky","Матрица должна быть квадратной для Cholesky");return std::int32_t{0};}
    if(function==Function::matrix_pca_argument){
        if(signature.name=="$matrix_pca_k_error")throw Error("E_ARGUMENT",location,"k must be >= 1","k должно быть >= 1");
        if(signature.name=="$matrix_pca_features_error")throw Error("E_ARGUMENT",location,"k cannot exceed number of features","k не может превышать число признаков");
        throw Error("E_ARGUMENT",location,"At least two samples required","Требуется как минимум два объекта");
    }
    if(function==Function::matrix_pca_iterations)return matrix_pca_iteration_limit(std::get<std::int32_t>(arguments[0]));
    if(function==Function::matrix_eigen_finite){if(!std::isfinite(std::get<double>(arguments[0]))){const auto index=std::to_string(std::get<std::int32_t>(arguments[1]))+","+std::to_string(std::get<std::int32_t>(arguments[2]));throw Error("E_ARGUMENT",location,"Matrix contains NaN or Infinity at ["+index+"]","Матрица содержит NaN или Infinity в позиции ["+index+"]");}return std::int32_t{0};}
    if(function==Function::matrix_eigen_argument){
        if(signature.name=="$matrix_eigen_tol_error")throw Error("E_RANGE",location,"tol must be > 0","Параметр tol должен быть > 0");
        if(signature.name=="$matrix_eigen_iter_error")throw Error("E_RANGE",location,"maxIter must be > 0","Параметр maxIter должен быть > 0");
        throw Error("E_ARGUMENT",location,"Matrix must be symmetric","Матрица должна быть симметричной");
    }
    if(function==Function::matrix_eigen_convergence){const auto iterations=std::to_string(std::get<std::int32_t>(arguments[0]));const auto& settings=pabc_number_settings(context.values);const auto off=to_utf8(format_vector_number(arguments[1],u"G",settings,location)),tol=to_utf8(format_vector_number(arguments[2],u"G",settings,location));const auto details=" (off="+off+", tol="+tol+")";throw Error("E_ML",location,"EigenSymmetric did not converge in "+iterations+" iterations"+details,"EigenSymmetric: не сошлось за "+iterations+" итераций"+details);}
    if(function==Function::matrix_nonempty_rows){if(std::get<std::int32_t>(arguments[0])==0)throw Error("E_ML",location,"Matrix is empty","Матрица пуста");return std::int32_t{0};}
    if(function==Function::matrix_square){if(std::get<std::int32_t>(arguments[0])!=std::get<std::int32_t>(arguments[1]))throw Error("E_ARGUMENT",location,"Matrix must be square","Матрица должна быть квадратной");return std::int32_t{0};}
    if(function==Function::matrix_argument_nil){const auto name=to_utf8(std::get<std::u16string>(arguments[0]));throw Error("E_ARGUMENT",location,"Argument "+name+" is null","Аргумент "+name+" равен nil");}
    if(function==Function::matrix_dimensions){
        const auto ar=std::get<std::int32_t>(arguments[0]),ac=std::get<std::int32_t>(arguments[1]),br=std::get<std::int32_t>(arguments[2]);
        const auto a=std::to_string(ar)+"x"+std::to_string(ac);const bool vector=signature.name=="$matrix_vector_size",product=signature.name=="$matrix_product_size";
        if(vector){if(ac!=br)throw Error("E_ML_DIMENSION",location,"Matrix-vector size mismatch: "+a+" * "+std::to_string(br),"Несоответствие размеров при умножении матрицы на вектор: "+a+" * "+std::to_string(br));}
        else{const auto bc=std::get<std::int32_t>(arguments[3]);if(product ? ac!=br : ar!=br || ac!=bc){const auto b=std::to_string(br)+"x"+std::to_string(bc);throw Error("E_ML_DIMENSION",location,std::string(product ? "Matrix multiply size mismatch: " : "Matrix size mismatch: ")+a+(product ? " * " : " vs ")+b,std::string(product ? "Несоответствие размеров при умножении матриц: " : "Несоответствие размеров матриц: ")+a+(product ? " * " : " и ")+b);}}
        return std::int32_t{0};
    }
    if(function==Function::matrix_axis_index){
        const auto index=std::get<std::int32_t>(arguments[0]),length=std::get<std::int32_t>(arguments[1]);const bool column=std::get<bool>(arguments[2]);
        if(index<0 || index>=length){const auto details=std::to_string(index)+" out of range [0.."+std::to_string(length)+")";throw Error("E_RANGE",location,std::string(column ? "Column index " : "Row index ")+details,std::string(column ? "Индекс столбца " : "Индекс строки ")+std::to_string(index)+" вне диапазона [0.."+std::to_string(length)+")");}
        return std::int32_t{0};
    }
    if(function==Function::matrix_size){if(std::get<std::int32_t>(arguments[0])<0 || std::get<std::int32_t>(arguments[1])<0)throw Error("E_RANGE",location,"Matrix size must be non-negative","Размеры матрицы должны быть неотрицательными");return std::int32_t{0};}
    if(function==Function::matrix_rows_empty)throw Error("E_ARGUMENT",location,"values cannot be empty","values не может быть пустым");
    if(function==Function::matrix_vector_nil)throw Error("E_ARGUMENT",location,"vector cannot be nil","Вектор не может быть nil");
    if(function==Function::matrix_rows_match){if(std::get<std::int32_t>(arguments[0])!=std::get<std::int32_t>(arguments[1]))throw Error("E_ARGUMENT",location,"matrix rows have different lengths","Строки матрицы имеют разную длину");return std::int32_t{0};}
    if(function==Function::vector_operator_lengths){
        const auto a=std::get<std::int32_t>(arguments[0]),b=std::get<std::int32_t>(arguments[1]);
        if(a!=b)throw Error("E_ARGUMENT",location,"Vector length mismatch: "+std::to_string(a)+" vs "+std::to_string(b),"Несоответствие длины векторов: "+std::to_string(a)+" и "+std::to_string(b));
        return std::int32_t{0};
    }
    if(function==Function::vector_divisor){if(std::get<double>(arguments[0])==0.0)throw Error("E_DIV_ZERO",location,"Division by zero in Vector / scalar","Деление на ноль при делении вектора на скаляр");return std::int32_t{0};}
    if(function==Function::vector_nonempty){if(std::get<std::int32_t>(arguments[0])==0)throw Error("E_ARGUMENT",location,"Vector is empty","Вектор пуст");return std::int32_t{0};}
    if(function==Function::ml_label_integer || function==Function::vector_integer_value){
        const auto value=std::get<double>(arguments[0]);const auto integer=checked_integer(round_even(value),location);
        if(std::abs(value-integer)>1e-12){
            if(function==Function::vector_integer_value){
                const auto index=std::to_string(std::get<std::int32_t>(arguments[1]));const auto text=to_utf8(format_number(arguments[0],Type::real,u"G15",number_settings(context.values),location));
                throw Error("E_ARGUMENT",location,"Vector contains non-integer value at index "+index+": "+text,"Вектор содержит нецелое значение на позиции "+index+": "+text);
            }
            throw Error("E_ARGUMENT",location,"Class labels must be integers","Метки классов должны быть целыми числами");
        }
        return integer;
    }
    if(function==Function::vector_slice_range || function==Function::matrix_row_slice_range){
        const auto start=std::get<std::int32_t>(arguments[0]),count=std::get<std::int32_t>(arguments[1]),length=std::get<std::int32_t>(arguments[2]);
        if(start<0)throw Error("E_ARGUMENT",location,"Start index must be non-negative","Начальный индекс не может быть отрицательным");
        if(count<0)throw Error("E_ARGUMENT",location,"Count must be non-negative","Количество элементов не может быть отрицательным");
        // The original unit adds Int32 indices without overflow checking.
        const auto end=std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(start)+static_cast<std::uint32_t>(count));
        if(end>length){const bool matrix=function==Function::matrix_row_slice_range;const auto details="start="+std::to_string(start)+", count="+std::to_string(count)+(matrix ? ", rows=" : ", length=")+std::to_string(length);throw Error("E_ARGUMENT",location,std::string(matrix ? "Matrix row slice out of range: " : "Vector slice out of range: ")+details,std::string(matrix ? "Срез строк матрицы выходит за границы: " : "Срез вектора выходит за границы: ")+details);}
        return std::int32_t{0};
    }
    if(function==Function::ml_vector_nil){
        const auto name=to_utf8(std::get<std::u16string>(arguments[0]));
        throw Error("E_ARGUMENT",location,name+" cannot be nil",name+" не может быть nil");
    }
    if(function==Function::ml_vector_lengths){
        const auto a=std::get<std::int32_t>(arguments[0]),b=std::get<std::int32_t>(arguments[1]);
        if(a!=b)throw Error("E_ML_DIMENSION",location,"Dimension mismatch: "+std::to_string(a)+" and "+std::to_string(b),"Размерности не совпадают: "+std::to_string(a)+" и "+std::to_string(b));
        return std::int32_t{0};
    }
    if(function==Function::vector_length){const auto n=std::get<std::int32_t>(arguments[0]);if(n<0)throw Error("E_RANGE",location,"Vector length must be non-negative","Длина вектора не может быть отрицательной");return n;}
    if(function==Function::vector_values_nil)throw Error("E_ARGUMENT",location,"values cannot be nil","values не может быть nil");
    if(function==Function::vector_format_value){
        auto format=std::holds_alternative<NilString>(arguments[1]) ? std::u16string{u"smart"} : std::get<std::u16string>(arguments[1]);if(format.empty())format=u"smart";
        if(format==u"smart"){
            const auto magnitude=std::abs(std::get<double>(arguments[0]));if(magnitude==0)return std::u16string{u"0"};
            if(magnitude>=1e-6 && magnitude<1e12){
                const auto& settings=number_settings(context.values);
                auto result=format_number(arguments[0],Type::real,magnitude>=1 ? u"F2" : u"F6",settings,location);
                while(result.ends_with(u"0"))result.pop_back();
                if(result.ends_with(settings.decimal))result.resize(result.size()-settings.decimal.size());
                return result;
            }
            format=u"G6";
        }
        return format_vector_number(arguments[0],format,number_settings(context.values),location);
    }
    if(function==Function::system_tick_count)return abc::system_tick_count(location);
    if(function==Function::resolve_random_seed){
        const auto seed=std::get<std::int32_t>(arguments[0]);
        context.values.write(std::get<std::shared_ptr<Cell>>(arguments[1]),seed>=0);
        return seed>=0 ? seed : abc::system_tick_count(location)&INT32_MAX;
    }
    if(function==Function::empty_sequence)throw runtime_error(RuntimeError::sequence_empty,location);
    if(function==Function::minmax_params_count){
        if(std::get<std::int32_t>(arguments[0])<=0){const bool maximum=signature.name=="$max_params_count";
            throw Error("E_ARGUMENT",location,maximum ? "Max requires at least one value" : "Min requires at least one value",
                maximum ? "Для Max нужно хотя бы одно значение" : "Для Min нужно хотя бы одно значение");}
        return false;
    }
    if(function==Function::array_extrema_bounds){
        const auto length=std::get<std::int32_t>(arguments[0]),index=std::get<std::int32_t>(arguments[1]);
        if(!length){
            const bool list=signature.name=="$list_extrema_bounds";
            throw Error("E_ARGUMENT",location,list ? "List cannot be empty" : "Array cannot be empty",list ? "Список не может быть пустым" : "Массив не может быть пустым");
        }
        if(index<0 || index>=length)throw runtime_error(RuntimeError::array_search_index,location);
        return false;
    }
    if(function==Function::sf_remin || function==Function::sf_remax){
        const auto& target=std::get<std::shared_ptr<Cell>>(arguments[0]);
        const auto replace=[&]<class T>(){
            const auto before=std::get<T>(target->value),candidate=std::get<T>(arguments[1]);
            return function==Function::sf_remin ? candidate<before : candidate>before;
        };
        if(signature.parameters[0]==Type::integer ? replace.operator()<std::int32_t>() : replace.operator()<double>())
            context.values.write(target,arguments[1]);
        return false;
    }
    if(function==Function::framework_float_parse)
        return parse_framework_float(signature.result,arguments[0],number_settings(context.values),location);
    if(function==Function::framework_float_try_parse) {
        const auto type=signature.parameters[1];
        const auto parsed=try_framework_float(type,arguments[0],number_settings(context.values),location);
        context.values.write(std::get<std::shared_ptr<Cell>>(arguments[1]),parsed ? *parsed : context.values.zero(type));
        return parsed.has_value();
    }
    if(function==Function::string_slice)return abc::string_slice(arguments,location,context.options);
    if(function==Function::nil_sequence_source){
        const bool predicate=signature.name=="$nil_sequence_predicate";
        const bool selector=signature.name=="$nil_sequence_function";
        const bool result_selector=signature.name=="$nil_result_selector";
        throw Error("E_ARGUMENT",location,predicate ? "Sequence predicate cannot be nil" : selector ? "Sequence function cannot be nil" : result_selector ? "Result selector cannot be nil" : "Sequence source cannot be nil",
            predicate ? "Предикат последовательности не может быть nil" : selector ? "Функция последовательности не может быть nil" : result_selector ? "Селектор результата не может быть nil" : "Источник последовательности не может быть nil");
    }
    if(function==Function::slice_from){
        const auto length=std::get<std::int32_t>(arguments[0]),step=std::get<std::int32_t>(arguments[1]);
        return slices::first(length,step);
    }
    if(function==Function::slice_to)return slices::last(std::get<std::int32_t>(arguments[0]),std::get<std::int32_t>(arguments[1]));
    if(function==Function::slice_validate || function==Function::slice_count){
        const auto step=std::get<std::int32_t>(arguments.back());
        if(function==Function::slice_validate){
            const auto situation=std::get<std::int32_t>(arguments[0]),length=std::get<std::int32_t>(arguments[1]);
            const auto from=std::get<std::int32_t>(arguments[2]),to=std::get<std::int32_t>(arguments[3]);
            slices::validate(situation,length,from,to,step,location);
            return {};
        }
        return slices::count(std::get<std::int32_t>(arguments[0]),std::get<std::int32_t>(arguments[1]),step,location);
    }
    if(function==Function::translate_message){
        if(std::holds_alternative<NilString>(arguments[0]))throw runtime_error(RuntimeError::nil_reference,location);
        const auto& message=string_text(arguments[0]);
        const auto first=message.find(u"!!");
        if(first==std::u16string::npos)return message;
        if(!std::holds_alternative<NilString>(arguments[1]) && string_text(arguments[1])==u"en"){
            const auto start=first+2,finish=message.find(u"!!",start);
            return message.substr(start,finish==std::u16string::npos ? finish : finish-start);
        }
        return message.substr(0,first);
    }
    if(typed_utils_eval(function))return utils_eval(context.values,arguments[0],signature.result,context.options);
    if(function==Function::graph_wpf){
        if(signature.name=="$graph_random_channel")
            return static_cast<std::uint8_t>(random.range(0,256,location));
        auto value=invoke_graph_command(signature.name,arguments,context.options,context.graph,location);
        if(signature.name=="$graph_close")throw ProgramTermination{0};
        return value;
    }
    if(function==Function::graph_abc){
        auto value=invoke_graphabc(signature.name,arguments,context.options,context.graph_abc,location);
        if(signature.name=="$graphabc_close")throw ProgramTermination{-1};
        return value;
    }
    if(function==Function::show_message){
        if(!context.options.show_message)
            throw Error("E_UI",location,"ShowMessage requires a graphical host",
                "Для ShowMessage нужна графическая среда");
        const auto title=arguments.size()==2 ? std::u16string_view(string_text(arguments[1]))
            : std::u16string_view(u"Сообщение");
        context.options.show_message(string_text(arguments[0]),title,location);
        return {};
    }
    switch(function){
    case Function::socket_server:return context.sockets.create_server(std::get<std::int32_t>(arguments[0]),location);
    case Function::socket_client:return context.sockets.create_client(location);
    case Function::socket_accept:return context.sockets.accept(std::get<std::int32_t>(arguments[0]),location,context.options);
    case Function::socket_connect:
        if(std::holds_alternative<NilString>(arguments[1]))throw runtime_error(RuntimeError::nil_reference,location);
        return context.sockets.connect(std::get<std::int32_t>(arguments[0]),string_text(arguments[1]),
            std::get<std::int32_t>(arguments[2]),location,context.options);
    case Function::socket_send:
        if(std::holds_alternative<NilString>(arguments[1]))throw runtime_error(RuntimeError::nil_reference,location);
        context.sockets.send(std::get<std::int32_t>(arguments[0]),string_text(arguments[1]),location,context.options);
        return false;
    case Function::socket_receive: {
        const auto& target=std::get<std::shared_ptr<Cell>>(arguments[1]);
        auto value=context.sockets.receive(std::get<std::int32_t>(arguments[0]),location,context.options);
        context.values.write(target,Value{std::move(value)});
        return false;
    }
    case Function::socket_close:
        context.sockets.close(std::get<std::int32_t>(arguments[0]));
        return false;
    case Function::send_command: case Function::request_command: {
        const auto [host,port]=context.client_server_address();
        const bool reply=function==Function::request_command;
        auto result=context.sockets.command(host,port,arguments[0],reply,location,context.options);
        if(reply)return result;
        return false;
    }
    default:break;
    }
    if(function==Function::float_to_str)
        return localize_number(format_scalar(arguments[0],location),pabc_number_settings(context.values),location);
    if (context.values.pabc_number_format) {
        const auto& format=pabc_number_settings(context.values);
        if (function==Function::str_to_real && arguments.size()==1)
            return parse_provider_real(arguments[0],format,location);
    }
    if(function==Function::terminate_program)throw ProgramTermination{arguments.empty() ? std::int32_t{0} : std::get<std::int32_t>(arguments[0])};
    if(function==Function::command_line_count)return context.environment.count(location);
    if(function==Function::command_line_parameter)return context.environment.parameter(std::get<std::int32_t>(arguments[0]),location);
    if(function==Function::executable_name)return context.environment.executable(location);
    if(function==Function::pascal_version)return std::u16string(u"3.2.0.1364");
    if(function==Function::reflected_type_name)return abc::reflected_type_name(context.values.program,std::get<ReflectedType>(arguments[0]),location,context.options);
    if(function==Function::contains_reference_types)return abc::contains_reference_types(context.values.program,std::get<ReflectedType>(arguments[0]),location,context.options);
    if(function==Function::disk_free || function==Function::disk_size){
        auto name=arguments[0];
        if(const auto* number=std::get_if<std::int32_t>(&name)){
            const auto first=*number==0 ? context.environment.parameter(0,location) : std::u16string{};
            name=disk_name_from_number(*number,first);
        }
        return disk_space(files,name,function==Function::disk_size,location,context.options);
    }
    if (function==Function::milliseconds) return context.timing.milliseconds(location);
    if (function==Function::milliseconds_delta) return context.timing.delta(location);
    if (function==Function::sleep) {
        const auto duration=std::get<std::int32_t>(arguments[0]);
        if(context.graph_abc.initialized && context.options.graph){
            // TimeContext checks cancellation at most every 20 ms, even for Sleep(-1).
            context.timing.sleep(duration,location,context.options,[&]{
                GraphCommand command{};
                command.kind=GraphCommand::Kind::process_events;
                command.surface=GraphSurface::abc;
                context.options.graph(command,location);
            });
        }else context.timing.sleep(duration,location,context.options);
        return std::int32_t{0};
    }
    if (function==Function::assertion) {
        if (std::get<bool>(arguments[0])) return false;
        std::string details;
        const bool message_present=arguments.size()==2 || arguments.size()==4 || (arguments.size()==3 && signature.parameters.back()==Type::string);
        if (arguments.size()>=3) {
            details=to_utf8(string_text(arguments[message_present ? 2 : 1]),true);
            const auto line=signature.parameters.back()==Type::integer ? std::get<std::int32_t>(arguments.back()) : 0;
            if (!details.empty()) details+=":"+std::to_string(line);
        }
        if (message_present) {
            const auto message=to_utf8(string_text(arguments[1]),true);
            if (!details.empty() && !message.empty()) details+=": ";
            details+=message;
        }
        throw runtime_error(RuntimeError::assertion_failed,location,details.empty() ? "" : ": "+details);
    }
    if (function==Function::regex_is_match || function==Function::regex_match_value)
        return regex_search(context.values,arguments[0],arguments[1],function==Function::regex_match_value,context.options);
    if (function>=Function::console_read && function<=Function::console_token) {
        if (!arguments.empty()) {
            context.write_text(std::holds_alternative<NilString>(arguments[0]) ? std::u16string_view{u"nil"} : std::u16string_view{string_text(arguments[0])},location);
            const auto& delimiter=context.print_delimiter();
            if (std::holds_alternative<NilString>(delimiter)) context.write_text(u"nil",location);
            else if (!string_text(delimiter).empty()) context.write_text(string_text(delimiter),location);
        }
        if (function==Function::console_line) return context.console.read_line(location);
        if (function==Function::console_token) return context.console.token(location);
        auto value=context.console.read(signature.result,location);
        if (function==Function::console_readln) context.console.skip_line(location);
        return value;
    }
    if (function == Function::get_dir) return files.directory(location);
    if (function==Function::random_reset) {
        if (arguments.empty()) random.randomize(location);
        else random.seed(std::get<std::int32_t>(arguments[0]));
        return false;
    }
    if (function==Function::random_integer || function==Function::random_char) {
        if (arguments.size()==1) return random.range(0,std::get<std::int32_t>(arguments[0]),location);
        auto first=function==Function::random_char ? std::int32_t(std::get<char16_t>(arguments[0])) : std::get<std::int32_t>(arguments[0]);
        auto last=function==Function::random_char ? std::int32_t(std::get<char16_t>(arguments[1])) : std::get<std::int32_t>(arguments[1]);
        if (first>last) std::swap(first,last);
        // PABCSystem uses an inclusive right bound by calling Next(first,last+1).
        if (last==INT32_MAX) throw runtime_error(RuntimeError::integer_overflow,location);
        const auto value=random.range(first,last+1,location);
        return function==Function::random_char ? Value{static_cast<char16_t>(value)} : Value{value};
    }
    if (function==Function::random_real || function==Function::random_rounded) {
        if (arguments.empty()) return random.unit(location);
        if (arguments.size()==1) return checked_real(random.unit(location)*std::abs(std::get<double>(arguments[0])),location);
        const auto original_first=std::get<double>(arguments[0]), original_last=std::get<double>(arguments[1]);
        const auto first=std::min(original_first,original_last), last=std::max(original_first,original_last);
        const auto digits=arguments.size()==3 ? std::get<std::int32_t>(arguments[2]) : 2;
        const auto step=function==Function::random_rounded && digits>=0 ? 1/std::pow(10.0,digits) : 0.0;
        const auto weighted=random.unit(location)*(last-first);
        const auto sampled=checked_real(first+weighted,location);
        if (function==Function::random_real || digits<0) return sampled;
        auto rounded=round_digits(sampled,digits,location);
        // Keep the source clamp order, including its behavior for reversed bounds.
        if (rounded<original_first) {
            rounded+=step; if (rounded>original_last) rounded=original_last;
        } else if (rounded>original_last) {
            rounded-=step; if (rounded<original_first) rounded=original_first;
        }
        return checked_real(rounded,location);
    }
    const auto& value = arguments.front();
    if (function==Function::big_cast) return big_cast(value,signature.result,location);
    if (function==Function::big_parse) {
        if (std::holds_alternative<NilString>(value)) throw runtime_error(RuntimeError::nil_reference,location);
        return parse_big(string_text(value),location,&context.options);
    }
    if (function==Function::big_real_divide) {
        const auto a=std::get<double>(big_cast(arguments[0],Type::real,location));
        const auto b=std::get<double>(big_cast(arguments[1],Type::real,location));
        if (!b) throw runtime_error(RuntimeError::division_zero,location);
        return checked_real(a/b,location);
    }
    if (const auto* big=std::get_if<BigInteger>(&value)) {
        if (function==Function::big_zero) return big->zero();
        if (function==Function::big_one) return big->bits()==1 && !big->negative();
        if (function==Function::big_even) return !big->odd();
        if (function==Function::sign) return std::int32_t(big->zero() ? 0 : big->negative() ? -1 : 1);
        if (function==Function::abs) return checked_big(location,[&]{return big->absolute();});
        if (function==Function::sqr) return big_binary(Op::multiply,*big,*big,location,context.options);
        if (function==Function::isqrt) {
            if (big->negative()) throw runtime_error(RuntimeError::math_domain,location);
            big_work((big->bits()/28+1)*(big->bits()/28+1),location,context.options);
            return checked_big(location,[&]{return big->square_root();});
        }
        if (function==Function::power) {
            const auto exponent=std::get<std::int32_t>(arguments[1]);
            if (exponent<0) throw runtime_error(RuntimeError::power_exponent,location);
            big_work(big->bits()/28+1,location,context.options);
            return checked_big(location,[&]{return big->power(static_cast<std::uint32_t>(exponent));});
        }
        if (function==Function::gcd || function==Function::lcm) {
            const auto& b=std::get<BigInteger>(arguments[1]);
            big_work((big->bits()/28+1)*(b.bits()/28+1),location,context.options);
            return checked_big(location,[&] {
                if (function==Function::gcd) return big->gcd(b);
                if (big->zero() || b.zero()) return BigInteger{};
                return big->divide(big->gcd(b)).first.absolute().multiply(b.absolute());
            });
        }
    }
    if (function>=Function::school_bin && function<=Function::school_tan_degrees) return invoke_school(function,arguments,location,context.options,context.school);
    if(function==Function::string_replace)return replace_framework_string(arguments,location,context.options);
    if(function==Function::drawing_color)return drawing_color_info(arguments,location);
    if (function==Function::string_lower || function==Function::string_upper) {
        if (std::holds_alternative<NilString>(value)) throw runtime_error(RuntimeError::nil_reference,location);
        const auto& text=string_text(value); std::u16string result; result.reserve(text.size()); std::size_t work=0;
        for (std::size_t i=0;i<text.size();++i) {
            if ((work&255U)==0 && context.options.cancelled && context.options.cancelled()) throw runtime_error(RuntimeError::cancelled,location);
            if (work++>=context.options.instruction_limit) throw runtime_error(RuntimeError::instruction_limit,location);
            char32_t point=text[i];
            if (point>=0xd800 && point<=0xdbff && i+1<text.size() && text[i+1]>=0xdc00 && text[i+1]<=0xdfff)
                point=0x10000+((point-0xd800)<<10)+(text[++i]-0xdc00);
            point=function==Function::string_lower ? unicode::to_lower(point) : unicode::to_upper(point);
            if (result.size()+(point>0xffff ? 2 : 1)>1'048'576) throw runtime_error(RuntimeError::string_limit,location);
            if (point<=0xffff) result+=static_cast<char16_t>(point);
            else { point-=0x10000; result+=static_cast<char16_t>(0xd800+(point>>10)); result+=static_cast<char16_t>(0xdc00+(point&1023)); }
        }
        return result;
    }
    if (function>=Function::character_lower && function<=Function::character_code) {
        const auto c=std::get<char16_t>(value);
        if (function==Function::character_code) return std::int32_t(c);
        if (function==Function::character_letter) return unicode::is_letter(c);
        if (function==Function::character_digit) return bool(unicode::category_bits(c)&4U);
        if (function==Function::character_is_lower) return bool(unicode::category_bits(c)&2U);
        if (function==Function::character_is_upper) return bool(unicode::category_bits(c)&1U);
        const auto point=function==Function::character_lower ? unicode::to_lower(c) : unicode::to_upper(c);
        return point<=0xffff ? static_cast<char16_t>(point) : c;
    }
    if (function==Function::format_value) return format_field(value,std::get<std::int32_t>(arguments[1]),arguments.size()==3 ? std::optional<std::int32_t>{std::get<std::int32_t>(arguments[2])} : std::nullopt,location);
    if (function==Function::gcd) {
        const auto calculate=[&]<class T>(T a,T b)->Value {
            if (a==std::numeric_limits<T>::min() || b==std::numeric_limits<T>::min())
                throw runtime_error(RuntimeError::integer_overflow,location);
            return std::gcd(a,b);
        };
        if (signature.result==Type::integer) return calculate(std::get<std::int32_t>(value),std::get<std::int32_t>(arguments[1]));
        return calculate(std::get<std::int64_t>(value),std::get<std::int64_t>(arguments[1]));
    }
    if (function==Function::lcm) {
        auto a=std::get<std::int64_t>(value), b=std::get<std::int64_t>(arguments[1]);
        if (!a || !b) return std::int64_t{0};
        if (a==INT64_MIN || b==INT64_MIN) throw runtime_error(RuntimeError::integer_overflow,location);
        if (a<0) a=-a;
        if (b<0) b=-b;
        const auto quotient=a/std::gcd(a,b);
        if (quotient>INT64_MAX/b) throw runtime_error(RuntimeError::integer_overflow,location);
        return quotient*b;
    }
    if (function==Function::files_read_to_end) return file_operations_read(files,value,location);
    if (function==Function::files_write_string) { file_operations_write(files,value,arguments[1],location); return false; }
    if (function==Function::windows_character) return windows1251_character(std::get<std::uint8_t>(value));
    if (function==Function::windows_ordinal) return windows1251_ordinal(std::get<char16_t>(value));
    if (function==Function::ordinal) {
        if (const auto* ch=std::get_if<char16_t>(&value)) return static_cast<std::uint16_t>(*ch);
        if (const auto* flag=std::get_if<bool>(&value)) return std::int32_t(*flag);
        return value;
    }
    if(function==Function::single_cast)return single_number(value,location);
    if(signature.result==Type::single && (function==Function::minimum || function==Function::maximum)){
        float chosen=std::get<float>(value);for(std::size_t i=1;i<arguments.size();++i){const auto next=std::get<float>(arguments[i]);if(function==Function::minimum ? next<chosen : next>chosen)chosen=next;}return chosen;
    }
    if(function==Function::abs && std::holds_alternative<float>(value))return std::fabs(std::get<float>(value));
    if (function==Function::subrange_integer_cast) {
        // Pascal's Integer->UInt64 conversion zero-extends its 32-bit pattern.
        // Signed 8/16-bit inputs use a sign-extended path in the original compiler.
        if(signature.result==Type::uint64 && std::holds_alternative<std::int32_t>(value))
            return static_cast<std::uint64_t>(static_cast<std::uint32_t>(std::get<std::int32_t>(value)));
        const auto bits=std::holds_alternative<std::uint64_t>(value) ? std::get<std::uint64_t>(value)
            : static_cast<std::uint64_t>(integral_number(value,location));
        switch (signature.result) {
        case Type::byte: return static_cast<std::uint8_t>(bits);
        case Type::shortint: return std::bit_cast<std::int8_t>(static_cast<std::uint8_t>(bits));
        case Type::word: return static_cast<std::uint16_t>(bits);
        case Type::smallint: return std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(bits));
        case Type::integer: return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(bits));
        case Type::longword: return static_cast<std::uint32_t>(bits);
        case Type::int64: return std::bit_cast<std::int64_t>(bits);
        default: return bits;
        }
    }
    if (function==Function::integer_cast) {
        if(std::holds_alternative<float>(value) || std::holds_alternative<double>(value))return floating_integer_cast(signature.result,value,location);
        if (wide_unsigned(signature.result)) return checked_unsigned_integer(signature.result,value,location);
        if (signature.result==Type::integer || signature.result==Type::int64) return checked_signed_integer(signature.result,value,location);
        return checked_small_integer(signature.result,integral_number(value,location,type_name(signature.result)),location);
    }
    if (function==Function::character) {
        const auto number=integral_number(value,location,"char");
        if (number<0 || number>65535) throw runtime_error(RuntimeError::number_range,location,"char");
        return static_cast<char16_t>(number);
    }
    if (function==Function::successor || function==Function::predecessor) {
        if (const auto* flag=std::get_if<bool>(&value)) return !*flag;
        return std::visit([&](const auto& v)->Value {
            using T=std::decay_t<decltype(v)>;
            if constexpr (std::is_integral_v<T>) {
                const bool up=function==Function::successor;
                if (up ? v==std::numeric_limits<T>::max() : v==std::numeric_limits<T>::min())
                    throw runtime_error(RuntimeError::integer_overflow,location);
                return static_cast<T>(up ? v+1 : v-1);
            } else throw runtime_error(RuntimeError::invalid_bytecode,location);
        },value);
    }
    if (function>=Function::text_assign && function<=Function::text_rename) {
        if (function==Function::text_open_read || function==Function::text_open_write || function==Function::text_open_append) {
            auto file=std::make_shared<TextFile>(); text_assign(files,*file,value,location);
            text_open(files,file,function==Function::text_open_read ? 0 : function==Function::text_open_write ? 1 : 2,location);
            return file;
        }
        auto& file=text_file(value,location);
        switch (function) {
        case Function::text_assign: text_assign(files,file,arguments[1],location); return false;
        case Function::text_reset: case Function::text_rewrite: case Function::text_append:
            if (arguments.size()==2) text_assign(files,file,arguments[1],location);
            text_open(files,std::get<std::shared_ptr<TextFile>>(value),function==Function::text_reset ? 0 : function==Function::text_rewrite ? 1 : 2,location); return false;
        case Function::text_close: file.close(location); return false;
        case Function::text_flush: file.flush(location); return false;
        case Function::text_eof: case Function::text_eoln: case Function::text_seek_eof: case Function::text_seek_eoln:
            return text_eof(file,function==Function::text_eoln || function==Function::text_seek_eoln,
                function==Function::text_seek_eof || function==Function::text_seek_eoln,location);
        case Function::text_read: return text_read(file,signature.result,location);
        case Function::text_read_line: { auto result=text_read(file,signature.result,location); text_skip_line(file,location); return result; }
        case Function::text_read_word: return text_word(file,location);
        case Function::text_skip_line: text_skip_line(file,location); return false;
        case Function::text_name: return text_name(file,false,location);
        case Function::text_full_name: return text_name(file,true,location);
        case Function::text_read_end: return text_read_end(file,location);
        case Function::text_erase: text_erase(files,file,location); return false;
        case Function::text_rename: text_rename(files,file,arguments[1],location); return false;
        default: throw runtime_error(RuntimeError::invalid_bytecode,location);
        }
    }
    if (function == Function::change_dir) { files.change_directory(string_text(value),location); return false; }
    if (function == Function::make_dir) { create_directory(files,string_text(value),location); return false; }
    if (function == Function::remove_dir) { remove_directory(files,string_text(value),location); return false; }
    if (function == Function::create_dir || function == Function::try_remove_dir || function == Function::set_current_dir) {
        try {
            if (function == Function::create_dir) create_directory(files,string_text(value),location);
            else if (function == Function::try_remove_dir) remove_directory(files,string_text(value),location);
            else files.change_directory(string_text(value),location);
            return true;
        } catch (const Error& error) { if (error.code!="E_IO") throw; return false; }
    }
    if (function == Function::delete_file) return delete_file(files,string_text(value));
    if (function == Function::rename_file || function == Function::rename_directory)
        return files.rename(string_text(value),string_text(arguments[1]),function==Function::rename_directory);
    if (function == Function::change_extension) return change_file_extension(value,arguments[1],location);
    if(function>=Function::extract_file_name && function<=Function::expand_file_name)
        return file_name_info(files,value,static_cast<FileNameMethod>(static_cast<unsigned>(function)-static_cast<unsigned>(Function::extract_file_name)),location,context.options);
    if (function == Function::read_all_text) return read_text_file(files,string_text(value),location);
    if (function == Function::file_exists) return file_exists(files,string_text(value));
    if (function == Function::write_all_text) {
        write_text_file(files,string_text(value),string_text(arguments[1]),location); return false;
    }
    if (auto result = invoke_text(function, arguments, location)) return std::move(*result);
    if (function == Function::minimum || function == Function::maximum) {
        Value result = value;
        for (const auto& next : arguments.subspan(1))
            if ((function == Function::minimum ? next < result : next > result)
                || (arguments.size()==2 && value_type(result)==Type::real && next==result)) result = next;
        return result;
    }
    if (function == Function::sign) {
        if (wide_unsigned(value_type(value))) return std::int32_t(unsigned_number(value,location)>0);
        if (small_integer(value_type(value))) { const auto n=integral_number(value,location); return std::int32_t((n>0)-(n<0)); }
        if (const auto* n = std::get_if<std::int32_t>(&value)) return std::int32_t((*n > 0) - (*n < 0));
        if (const auto* n = std::get_if<std::int64_t>(&value)) return std::int32_t((*n > 0) - (*n < 0));
        const auto n = std::get<double>(value);
        return std::int32_t((n > 0) - (n < 0));
    }
    if (function == Function::abs || function == Function::sqr) {
        if (function==Function::sqr && signature.result==Type::uint64) {
            const auto n=unsigned_number(value,location);
            if (n && n>UINT64_MAX/n) throw runtime_error(RuntimeError::integer_overflow,location);
            return n*n;
        }
        if (wide_unsigned(value_type(value))) return value;
        if (small_integer(value_type(value))) {
            const auto n=integral_number(value,location);
            if (function==Function::sqr) return static_cast<std::int32_t>(n*n);
            const auto magnitude=n<0 ? -n : n;
            if (magnitude>small_integer_bounds(value_type(value)).second) throw runtime_error(RuntimeError::integer_overflow,location);
            return checked_small_integer(value_type(value),magnitude,location);
        }
        if (const auto* n = std::get_if<std::int32_t>(&value)) {
            if (function == Function::sqr) return std::int64_t(*n) * std::int64_t(*n);
            if (*n == std::numeric_limits<std::int32_t>::min()) throw runtime_error(RuntimeError::integer_overflow, location);
            return std::int32_t(*n < 0 ? -*n : *n);
        }
        if (const auto* n = std::get_if<std::int64_t>(&value)) {
            if (function == Function::sqr) {
                if (*n < -3'037'000'499LL || *n > 3'037'000'499LL)
                    throw runtime_error(RuntimeError::integer_overflow, location);
                return *n * *n;
            }
            if (*n == std::numeric_limits<std::int64_t>::min()) throw runtime_error(RuntimeError::integer_overflow, location);
            return std::int64_t(*n < 0 ? -*n : *n);
        }
        const auto n = std::get<double>(value);
        if(function==Function::abs)return std::abs(n);
        return checked_real(n*n,location);
    }
    if (function == Function::isqrt) {
        const auto n = std::get<std::int64_t>(value);
        if (n < 0) throw runtime_error(RuntimeError::math_domain, location);
        std::int64_t lower = 0, upper = 3'037'000'500LL;
        while (lower + 1 < upper) {
            const auto middle = lower + (upper - lower) / 2;
            if (middle <= n / middle) lower = middle;
            else upper = middle;
        }
        return lower;
    }
    if (signature.parameters.front() == Type::string) {
        const auto& text = string_text(value);
        if (function == Function::length) {
            if (text.size() > static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()))
                throw runtime_error(RuntimeError::integer_overflow, location);
            return static_cast<std::int32_t>(text.size());
        }
        if (function == Function::copy) {
            const auto index = std::max(std::get<std::int32_t>(arguments[1]), std::int32_t{1});
            const auto count = std::get<std::int32_t>(arguments[2]);
            const auto start = static_cast<std::size_t>(index - 1);
            if (start >= text.size() || count <= 0) return std::u16string{};
            return text.substr(start, static_cast<std::size_t>(count));
        }
        const auto& other = string_text(arguments[1]);
        if (function == Function::concat) {
            constexpr std::size_t limit = 1'048'576;
            if (text.size() > limit || other.size() > limit - text.size())
                throw runtime_error(RuntimeError::string_limit, location);
            return text + other;
        }
        // Pos/LastPos take (substring, text, optional one-based starting index).
        if (text.empty()) return std::int32_t{0};
        if (std::holds_alternative<NilString>(arguments[1])) throw runtime_error(RuntimeError::nil_reference,location);
        const auto from = arguments.size() == 3 ? std::get<std::int32_t>(arguments[2])
            : function == Function::pos ? 1 : static_cast<std::int32_t>(other.size());
        if (text.empty() || from > static_cast<std::int64_t>(other.size())) return std::int32_t{0};
        // LastPos('', '') is handled above, and empty haystacks have no match.
        if (other.empty() && (arguments.size() == 2 || (function == Function::last_pos && from == 0))) return std::int32_t{0};
        if (from < 1) throw runtime_error(RuntimeError::string_index, location);
        const auto start = static_cast<std::size_t>(from - 1);
        const bool last = function == Function::last_pos;
        const auto haystack = last ? std::u16string_view(other).substr(0, start + 1)
            : std::u16string_view(other).substr(start);
        const auto found = search(text, haystack, last);
        return found == std::u16string::npos ? std::int32_t{0}
            : static_cast<std::int32_t>(found + (last ? 0 : start) + 1);
    }
    const auto x = std::get<double>(value);
    if (((function == Function::log2 || function == Function::log10) && x <= 0)
        || (function == Function::logn && (x <= 0 || x == 1 || std::get<double>(arguments[1]) <= 0)))
        throw runtime_error(RuntimeError::math_domain, location);
    double result = 0;
    switch (function) {
    case Function::atan2: result=std::atan2(x,std::get<double>(arguments[1])); break;
    case Function::hypot: {
        const auto a=std::abs(x), b=std::abs(std::get<double>(arguments[1]));
        const auto high=std::max(a,b), low=std::min(a,b);
        const auto ratio=high>0 ? low/high : 0;
        result=high*std::sqrt(1+ratio*ratio); break;
    }
    case Function::lerp: result=x+(std::get<double>(arguments[1])-x)*std::get<double>(arguments[2]); break;
    case Function::remap: {
        const auto a=std::get<double>(arguments[1]), b=std::get<double>(arguments[2]);
        if (a==b) throw runtime_error(RuntimeError::division_zero,location);
        const auto first=std::get<double>(arguments[3]), last=std::get<double>(arguments[4]);
        result=first+((x-a)/(b-a))*(last-first); break;
    }
    case Function::sin: result = std::sin(x); break;
    case Function::sinh: result = std::sinh(x); break;
    case Function::cos: result = std::cos(x); break;
    case Function::cosh: result = std::cosh(x); break;
    case Function::tan: result = std::tan(x); break;
    case Function::tanh: result = std::tanh(x); break;
    case Function::arcsin: result = std::asin(x); break;
    case Function::arccos: result = std::acos(x); break;
    case Function::arctan: result = std::atan(x); break;
    case Function::exp: result = std::exp(x); break;
    case Function::ln: result = std::log(x); break;
    case Function::log2: result = std::log2(x); break;
    case Function::log10: result = std::log10(x); break;
    case Function::logn: result = std::log(std::get<double>(arguments[1])) / std::log(x); break;
    case Function::sqrt: result = std::sqrt(x); break;
    case Function::cbrt: result = std::cbrt(x); break;
    case Function::power:
        if (signature.parameters[1] == Type::integer) result = std::pow(x, std::get<std::int32_t>(arguments[1]));
        else result = std::pow(x, std::get<double>(arguments[1]));
        break;
    case Function::round:
        if (arguments.size() == 1) return checked_integer(round_even(x), location);
        else {
            const auto digits = std::get<std::int32_t>(arguments[1]);
            result = round_digits(x,digits,location);
            break;
        }
    case Function::trunc: return checked_integer(std::trunc(x), location);
    case Function::floor: return checked_integer(std::floor(x), location);
    case Function::ceil: return checked_integer(std::ceil(x), location);
    case Function::int_part: result = std::trunc(x); break;
    case Function::frac: result = x - std::trunc(x); break;
    case Function::deg_to_rad: result = x * std::numbers::pi / 180.0; break;
    case Function::rad_to_deg: result = x * 180.0 / std::numbers::pi; break;
    default: throw runtime_error(RuntimeError::invalid_bytecode, location);
    }
    if(function==Function::sqrt || function==Function::exp || function==Function::ln)return result;
    return checked_real(result, location);
}
} // namespace abc::stdlib
