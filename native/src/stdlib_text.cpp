#include "stdlib.hpp"
#include "diagnostics.hpp"
#include "number.hpp"
#include "number_format.hpp"
#include "integer_values.hpp"
#include "big_integer_runtime.hpp"
#include "console_input.hpp"
#include "text_file.hpp"
#include "string_slice_assignment.hpp"
#include "floating_parse.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>
#include <type_traits>

namespace abc::stdlib {
namespace {
bool ascii_space(char16_t c) { return c == u' ' || (c >= 9 && c <= 13); }
bool unicode_space(char16_t c) {
    return ascii_space(c) || c == 0x85 || c == 0xa0 || c == 0x1680
        || (c >= 0x2000 && c <= 0x200a) || c == 0x2028 || c == 0x2029
        || c == 0x202f || c == 0x205f || c == 0x3000;
}
std::u16string_view number_text(std::u16string_view text, bool unicode) {
    auto space = unicode ? unicode_space : ascii_space;
    // Numeric .NET parsing permits NUL padding only after all whitespace.
    if (!unicode) while (!text.empty() && text.back() == 0) text.remove_suffix(1);
    while (!text.empty() && space(text.front())) text.remove_prefix(1);
    while (!text.empty() && space(text.back())) text.remove_suffix(1);
    return text;
}
template<class T> Value parse_integer(std::u16string_view text, SourceLocation location) {
    constexpr bool small = sizeof(T) == 4;
    const auto name = small ? "integer" : "int64";
    text = number_text(text, small);
    bool negative = false;
    if (!text.empty() && (text.front() == u'+' || text.front() == u'-')) {
        negative = text.front() == u'-'; text.remove_prefix(1);
    }
    if (text.empty()) throw runtime_error(RuntimeError::number_text, location, name);
    using U = std::make_unsigned_t<T>;
    const U maximum = static_cast<U>(std::numeric_limits<T>::max());
    const U limit = negative ? maximum + U{1} : maximum;
    U magnitude = 0;
    bool overflow = false;
    for (auto c : text) {
        if (c < u'0' || c > u'9') throw runtime_error(RuntimeError::number_text, location, name);
        const U digit = static_cast<U>(c - u'0');
        if (magnitude > (limit - digit) / 10) overflow = true;
        if constexpr (small) if (overflow) throw runtime_error(RuntimeError::number_range, location, name);
        if (!overflow) magnitude = magnitude * 10 + digit;
    }
    if (overflow) throw runtime_error(RuntimeError::number_range, location, name);
    if (negative && magnitude == maximum + U{1}) return std::numeric_limits<T>::min();
    return static_cast<T>(negative ? -static_cast<T>(magnitude) : static_cast<T>(magnitude));
}

template<class Float=double> Float parse_decimal(std::u16string_view source, std::u16string_view separator,
    char16_t group, SourceLocation location,bool allow_group=true,const NumberFormatSettings* provider=nullptr) {
    if (separator.empty()) throw runtime_error(RuntimeError::decimal_separator, location);
    const auto text = number_text(source, false);
    // Framework special-symbol recognition trims Unicode whitespace separately
    // from numeric parsing; its fallback does not accept numeric NUL padding.
    if(!provider && number_text(source,true)==u"NaN")return -std::numeric_limits<Float>::quiet_NaN();
    std::string normalized;
    normalized.reserve(text.size());
    std::size_t position = 0;
    const auto grouping=provider?std::u16string_view(provider->group):std::u16string_view(&group,1);
    const auto positive_sign=provider?std::u16string_view(provider->positive):u"+";
    const auto negative_sign=provider?std::u16string_view(provider->negative):u"-";
    const auto take_sign=[&] {
        const auto rest=text.substr(position);
        if (!positive_sign.empty() && rest.starts_with(positive_sign)) {
            position+=positive_sign.size();
            normalized.push_back('+');
        } else if (!negative_sign.empty() && rest.starts_with(negative_sign)) {
            position+=negative_sign.size();
            normalized.push_back('-');
        }
    };
    take_sign();
    bool digit = false, decimal = false, exponent = false, exponent_digit = false;
    while (position < text.size()) {
        const auto c = text[position];
        if (c >= u'0' && c <= u'9') {
            normalized += static_cast<char>(c); ++position;
            if (exponent) exponent_digit = true; else digit = true;
        } else if (!exponent && !decimal && text.substr(position).starts_with(separator)) {
            normalized += '.'; position += separator.size(); decimal = true;
        } else if (!exponent && digit && (c == u'e' || c == u'E')) {
            normalized += 'e'; ++position; exponent = true;
            take_sign();
        } else if (allow_group && !exponent && !decimal && digit && !grouping.empty()
            && text.substr(position).starts_with(grouping)) {
            position+=grouping.size();
        } else throw runtime_error(RuntimeError::number_text, location, (std::is_same_v<Float,float> ? "single" : "real"));
    }
    if (!digit || (exponent && !exponent_digit)) throw runtime_error(RuntimeError::number_text, location, (std::is_same_v<Float,float> ? "single" : "real"));
    auto view = std::string_view(normalized);
    if (view.starts_with('+')) view.remove_prefix(1);
    Float result = 0;
    const auto parsed=[&]{if constexpr(std::is_same_v<Float,float>)return parse_single(view,result);else return parse_real(view,result);}();
    if (!parsed) {
        // Unlike source literals, .NET string conversion rounds tiny numbers to zero.
        auto magnitude = view;
        const bool negative = magnitude.starts_with('-');
        if (negative) magnitude.remove_prefix(1);
        const auto e = magnitude.find_first_of("eE");
        const auto mantissa = magnitude.substr(0, e);
        int power = 0;
        if (e != std::string_view::npos) {
            auto exponent_text = magnitude.substr(e + 1);
            bool minus = exponent_text.starts_with('-');
            if (minus || exponent_text.starts_with('+')) exponent_text.remove_prefix(1);
            for (auto c : exponent_text) power = std::min(1'000'000, power * 10 + (c - '0'));
            if (minus) power = -power;
        }
        const auto dot = mantissa.find('.');
        const auto before = dot == std::string_view::npos ? mantissa.size() : dot;
        int digit_index = 0;
        bool nonzero = false;
        for (auto c : mantissa) {
            if (c == '.') continue;
            if (c != '0') { nonzero = true; break; }
            ++digit_index;
        }
        if (!nonzero || power + static_cast<int>(before) - digit_index - 1 <= -324)
            return negative ? -Float{0} : Float{0};
        throw runtime_error(RuntimeError::number_range, location, (std::is_same_v<Float,float> ? "single" : "real"));
    }
    return result;
}

std::u16string format_number(const Value& value, SourceLocation location) {
    if(std::holds_alternative<double>(value) || std::holds_alternative<float>(value)){
        const auto number=std::holds_alternative<double>(value) ? std::get<double>(value) : static_cast<double>(std::get<float>(value));
        if(std::isnan(number))return u"NaN";
        if(std::isinf(number))return number<0 ? u"-Infinity" : u"Infinity";
    }
    char buffer[128];
    std::to_chars_result converted;
    if (const auto* n = std::get_if<std::int32_t>(&value)) converted = std::to_chars(buffer, buffer + sizeof buffer, *n);
    else if (const auto* wide = std::get_if<std::int64_t>(&value)) converted = std::to_chars(buffer, buffer + sizeof buffer, *wide);
    else if(const auto* single=std::get_if<float>(&value))converted=std::to_chars(buffer,buffer+sizeof buffer,*single,std::chars_format::general);
    else converted = std::to_chars(buffer, buffer + sizeof buffer, std::get<double>(value), std::chars_format::general);
    if (converted.ec != std::errc{}) throw runtime_error(RuntimeError::number_format, location);
    std::string text(buffer, converted.ptr);
    if (const auto e = text.find('e'); e != std::string::npos) {
        int power = 0;
        auto digits = std::string_view(text).substr(e + 1);
        if (digits.starts_with('+')) digits.remove_prefix(1);
        const auto parsed = std::from_chars(digits.data(), digits.data() + digits.size(), power);
        if (parsed.ec != std::errc{}) throw runtime_error(RuntimeError::number_format, location);
        if (power >= -4 && power < (std::holds_alternative<float>(value) ? 9 : 17)) {
            const bool negative = text.front() == '-';
            std::string mantissa = text.substr(negative ? 1 : 0, e - (negative ? 1 : 0));
            if (const auto dot = mantissa.find('.'); dot != std::string::npos) mantissa.erase(dot, 1);
            const auto point = power + 1;
            if (point <= 0) text = "0." + std::string(static_cast<std::size_t>(-point), '0') + mantissa;
            else if (static_cast<std::size_t>(point) >= mantissa.size()) text = mantissa + std::string(static_cast<std::size_t>(point) - mantissa.size(), '0');
            else { text = mantissa; text.insert(static_cast<std::size_t>(point), "."); }
            if (negative) text.insert(text.begin(), '-');
        } else text[e] = 'E';
    }
    return std::u16string(text.begin(), text.end());
}
} // namespace

bool unicode_whitespace(char16_t character) { return unicode_space(character); }
double parse_provider_real(const Value& input,const NumberFormatSettings& format,SourceLocation location) {
    if (std::holds_alternative<NilString>(input)) return 0.0;
    const auto& text=string_text(input);
    const auto trimmed=number_text(text,false);
    try {
        return parse_decimal(text,format.decimal,0,location,true,&format);
    } catch (const Error& error) {
        if (error.code!="E_FORMAT") throw;
        if (trimmed==format.nan) return -std::numeric_limits<double>::quiet_NaN();
        if (trimmed==format.positive_infinity) return std::numeric_limits<double>::infinity();
        if (trimmed==format.negative_infinity) return -std::numeric_limits<double>::infinity();
        throw;
    }
}

std::optional<Value> try_parse_number(Type type, const Value& source, SourceLocation location,bool single_groups,bool single_nil_zero) {
    if (std::holds_alternative<NilString>(source)) {
        if(type==Type::single && single_nil_zero)return Value{0.0F};
        if (type==Type::integer) throw runtime_error(RuntimeError::nil_reference,location);
        return std::nullopt;
    }
    try {
        const auto& source_text=string_text(source);
        if (type==Type::big_integer) return parse_big(source_text,location);
        if (type==Type::integer) return parse_integer<std::int32_t>(source_text,location);
        if (type==Type::int64) return parse_integer<std::int64_t>(source_text,location);
        if (type==Type::real) return parse_decimal(source_text,u".",u',',location,false);
        if(type==Type::single)return parse_decimal<float>(source_text,u".",u',',location,single_groups);
        if (type==Type::uint64 || type==Type::longword) {
            auto text=number_text(source_text,false);
            const bool negative=!text.empty() && text.front()==u'-';
            if (!text.empty() && (text.front()==u'+' || text.front()==u'-')) text.remove_prefix(1);
            std::uint64_t magnitude=0;
            if (text.empty()) return std::nullopt;
            const auto limit=type==Type::uint64 ? UINT64_MAX : static_cast<std::uint64_t>(UINT32_MAX);
            for (auto c:text) {
                if (c<u'0' || c>u'9') return std::nullopt;
                const auto digit=static_cast<unsigned>(c-u'0');
                if (magnitude>(limit-digit)/10) return std::nullopt;
                magnitude=magnitude*10+digit;
            }
            if (negative && magnitude) return std::nullopt;
            return type==Type::uint64 ? Value{magnitude} : Value{static_cast<std::uint32_t>(magnitude)};
        }
        if (small_integer(type)) return checked_small_integer(type,std::get<std::int64_t>(parse_integer<std::int64_t>(source_text,location)),location);
        throw runtime_error(RuntimeError::invalid_bytecode,location);
    } catch (const Error& error) {
        if (error.code!="E_FORMAT" && error.code!="E_OVERFLOW") throw;
        return std::nullopt;
    }
}

std::pair<std::u16string,std::int32_t> read_string_word(const Value& source, std::int32_t position,
    SourceLocation location, const ExecutionOptions& options, bool skip_only) {
    if (std::holds_alternative<NilString>(source)) throw runtime_error(RuntimeError::nil_reference,location);
    const auto& text=string_text(source);
    if (position<1 || (!skip_only && static_cast<std::size_t>(position)>text.size()+1)) throw runtime_error(RuntimeError::index_bounds,location);
    auto index=static_cast<std::size_t>(position-1);
    const auto check=[&] { if ((index&255U)==0 && options.cancelled && options.cancelled()) throw runtime_error(RuntimeError::cancelled,location); };
    while (index<text.size() && unicode_space(text[index])) { check(); ++index; }
    const auto start=index;
    if (!skip_only) while (index<text.size() && !unicode_space(text[index])) { check(); ++index; }
    return {skip_only ? std::u16string{} : text.substr(start,index-start),static_cast<std::int32_t>(index+1)};
}
std::pair<std::int32_t,std::int32_t> read_string_integer(const Value& source, std::int32_t position,
    SourceLocation location, const ExecutionOptions& options) {
    if (std::holds_alternative<NilString>(source)) throw runtime_error(RuntimeError::nil_reference,location);
    const auto& text=string_text(source);
    if (position<1) throw runtime_error(RuntimeError::index_bounds,location);
    auto index=static_cast<std::size_t>(position-1);
    while (index<text.size() && unicode_space(text[index])) {
        if ((index&255U)==0 && options.cancelled && options.cancelled()) throw runtime_error(RuntimeError::cancelled,location);
        ++index;
    }
    bool negative=false;
    if (index<text.size() && (text[index]==u'+' || text[index]==u'-')) { negative=text[index]==u'-'; ++index; }
    if (index>=text.size() || text[index]<u'0' || text[index]>u'9') throw runtime_error(RuntimeError::number_text,location,"integer");
    std::uint32_t magnitude=0; const std::uint32_t limit=negative ? 2'147'483'648U : 2'147'483'647U;
    while (index<text.size() && text[index]>=u'0' && text[index]<=u'9') {
        if ((index&255U)==0 && options.cancelled && options.cancelled()) throw runtime_error(RuntimeError::cancelled,location);
        const auto digit=static_cast<unsigned>(text[index]-u'0');
        if (magnitude>(limit-digit)/10) throw runtime_error(RuntimeError::number_range,location,"integer");
        magnitude=magnitude*10+digit; ++index;
        // ParseCoreFrom stops immediately after recognizing the special Int32 minimum.
        if (negative && magnitude==2'147'483'648U) break;
    }
    const auto value=magnitude==2'147'483'648U ? INT32_MIN : negative ? -static_cast<std::int32_t>(magnitude) : static_cast<std::int32_t>(magnitude);
    return {value,static_cast<std::int32_t>(index+1)};
}

std::optional<Value> invoke_text(Function function, std::span<const Value> arguments, SourceLocation location) {
    switch (function) {
    case Function::clip_short_string: {
        if(std::holds_alternative<NilString>(arguments[0]))return std::u16string{};
        const auto length=std::get<std::int32_t>(arguments[1]);
        if(length<0)throw runtime_error(RuntimeError::index_bounds,location);
        return string_text(arguments[0]).substr(0,static_cast<std::size_t>(length));
    }
    case Function::get_short_string_char: {
        const auto index=std::get<std::int32_t>(arguments[1]),capacity=std::get<std::int32_t>(arguments[2]);
        const auto& text=string_text(arguments[0]);
        if(index<0)throw runtime_error(RuntimeError::index_bounds,location);
        const auto position=static_cast<std::size_t>(index);
        if(position>0 && position<=text.size())return text[position-1];
        if(index==0 || index>capacity){
            if(std::holds_alternative<NilString>(arguments[0]))throw runtime_error(RuntimeError::nil_reference,location);
            if(index==0)return static_cast<char16_t>(text.size());
            throw runtime_error(RuntimeError::index_bounds,location);
        }
        return char16_t{};
    }
    case Function::set_short_string_char: {
        const auto index=std::get<std::int32_t>(arguments[1]),capacity=std::get<std::int32_t>(arguments[2]);
        if(index<=0 || index>capacity)throw runtime_error(RuntimeError::index_bounds,location);
        auto text=string_text(arguments[0]);
        const auto position=static_cast<std::size_t>(index-1);
        if(position<text.size())text[position]=std::get<char16_t>(arguments[3]);
        return text;
    }
    case Function::string_pad_left: case Function::string_pad_right:
    case Function::string_substring: case Function::string_insert_at: case Function::string_remove_at: {
        if (std::holds_alternative<NilString>(arguments[0])) throw runtime_error(RuntimeError::nil_reference,location);
        const auto& text=string_text(arguments[0]); const auto position=std::get<std::int32_t>(arguments[1]);
        if (function==Function::string_pad_left || function==Function::string_pad_right) {
            if (position<0) throw runtime_error(RuntimeError::field_width,location);
            const auto width=static_cast<std::size_t>(position);
            if (width<=text.size()) return text;
            if (width>1'048'576) throw runtime_error(RuntimeError::string_limit,location);
            const auto padding=arguments.size()==3 ? std::get<char16_t>(arguments[2]) : u' ';
            auto result=std::u16string(width-text.size(),padding);
            if (function==Function::string_pad_left) result+=text; else result.insert(0,text);
            return result;
        }
        if (function==Function::string_insert_at && std::holds_alternative<NilString>(arguments[2]))
            throw runtime_error(RuntimeError::nil_reference,location);
        if (position<0 || static_cast<std::size_t>(position)>text.size()) throw runtime_error(RuntimeError::index_bounds,location);
        const auto start=static_cast<std::size_t>(position);
        if (function==Function::string_insert_at) {
            const auto& inserted=string_text(arguments[2]);
            if (inserted.size()>1'048'576-text.size()) throw runtime_error(RuntimeError::string_limit,location);
            auto result=text; result.insert(start,inserted); return result;
        }
        const auto count=arguments.size()==3 ? std::get<std::int32_t>(arguments[2]) : static_cast<std::int32_t>(text.size()-start);
        if (count<0 || static_cast<std::size_t>(count)>text.size()-start) throw runtime_error(RuntimeError::index_bounds,location);
        if (function==Function::string_substring) return text.substr(start,static_cast<std::size_t>(count));
        auto result=text; result.erase(start,static_cast<std::size_t>(count)); return result;
    }
    case Function::string_length:
        if (std::holds_alternative<NilString>(arguments[0])) throw runtime_error(RuntimeError::nil_reference,location);
        return static_cast<std::int32_t>(string_text(arguments[0]).size());
    case Function::to_digit: {
        const auto ch=std::get<char16_t>(arguments[0]);
        if (ch<u'0' || ch>u'9') throw runtime_error(RuntimeError::character_digit,location);
        return std::int32_t(ch-u'0');
    }
    case Function::string_of_char: {
        const auto length=std::get<std::int32_t>(arguments[1]);
        if (length<0) throw runtime_error(RuntimeError::string_length,location);
        if (length>1'048'576) throw runtime_error(RuntimeError::string_limit,location);
        return std::u16string(static_cast<std::size_t>(length),std::get<char16_t>(arguments[0]));
    }
    case Function::repeat_string: {
        const bool reversed=value_type(arguments[0])==Type::integer;
        const auto& text=string_text(arguments[reversed ? 1 : 0]);
        const auto count=std::get<std::int32_t>(arguments[reversed ? 0 : 1]);
        if (count<=0 || text.empty()) return std::u16string{};
        if (text.size()>1'048'576 || static_cast<std::size_t>(count)>1'048'576/text.size())
            throw runtime_error(RuntimeError::string_limit,location);
        std::u16string result; result.reserve(text.size()*static_cast<std::size_t>(count));
        for (std::int32_t i=0;i<count;++i) result+=text;
        return result;
    }
    case Function::resize_string: {
        const auto& original = string_text(arguments[0]);
        const auto length = std::get<std::int32_t>(arguments[1]);
        if (length < 0) throw runtime_error(RuntimeError::string_length, location);
        if (length > 1'048'576) throw runtime_error(RuntimeError::string_limit, location);
        auto result = original;
        result.resize(static_cast<std::size_t>(length), u' ');
        return result;
    }
    case Function::insert_string: {
        const auto& substring = string_text(arguments[0]);
        const auto& original = string_text(arguments[1]);
        const auto index = std::get<std::int32_t>(arguments[2]);
        constexpr std::size_t limit = 1'048'576;
        if (original.size() > limit || substring.size() > limit - original.size())
            throw runtime_error(RuntimeError::string_limit, location);
        const auto start = index < 1 ? std::size_t{0}
            : std::min(original.size(), static_cast<std::size_t>(index - 1));
        auto result = original;
        result.insert(start, substring);
        return result;
    }
    case Function::delete_string: {
        if (std::holds_alternative<NilString>(arguments[0])) return arguments[0];
        const auto& original = string_text(arguments[0]);
        const auto index = std::get<std::int32_t>(arguments[1]), count = std::get<std::int32_t>(arguments[2]);
        if (index < 1 || count <= 0 || static_cast<std::size_t>(index - 1) >= original.size()) return original;
        auto result = original;
        result.erase(static_cast<std::size_t>(index - 1), static_cast<std::size_t>(count));
        return result;
    }
    case Function::int_to_str: case Function::float_to_str: return format_number(arguments[0], location);
    case Function::str_to_int:
        if (std::holds_alternative<NilString>(arguments[0])) throw runtime_error(RuntimeError::nil_reference,location);
        return parse_integer<std::int32_t>(string_text(arguments[0]), location);
    case Function::str_to_int64:
        if (std::holds_alternative<NilString>(arguments[0])) return std::int64_t{0};
        return parse_integer<std::int64_t>(string_text(arguments[0]), location);
    case Function::to_integer_default: case Function::to_real_default: {
        const auto parsed=try_parse_number(function==Function::to_integer_default ? Type::integer : Type::real,arguments[0],location);
        return parsed ? *parsed : arguments[1];
    }
    case Function::is_integer: case Function::is_real:
        return try_parse_number(function==Function::is_integer ? Type::integer : Type::real,arguments[0],location).has_value();
    case Function::str_to_single:
        if(std::holds_alternative<NilString>(arguments[0]))throw runtime_error(RuntimeError::nil_reference,location);
        return parse_decimal<float>(string_text(arguments[0]),u".",u'.',location);
    case Function::parse_real: case Function::str_to_real: {
        if (arguments.size()==2 && string_text(arguments[1]).empty()) throw runtime_error(RuntimeError::decimal_separator,location);
        if (std::holds_alternative<NilString>(arguments[0])) {
            if (function==Function::parse_real) throw Error("E_ARGUMENT",location,
                "String cannot be nil (parameter: s)","Строка не может быть nil (параметр s)");
            return 0.0;
        }
        try{
            return parse_decimal(string_text(arguments[0]), arguments.size() == 2
                ? std::u16string_view(string_text(arguments[1])) : u".", arguments.size() == 2 ? u',' : u'.', location);
        }catch(const Error& error){
            if(error.code!="E_FORMAT")throw;
            const auto text=number_text(string_text(arguments[0]),false);
            if(text==u"Infinity")return std::numeric_limits<double>::infinity();
            if(text==u"-Infinity")return -std::numeric_limits<double>::infinity();
            throw;
        }
    }
    case Function::compare_str: {
        const auto& left = string_text(arguments[0]);
        const auto& right = string_text(arguments[1]);
        for (std::size_t i = 0; i < std::min(left.size(), right.size()); ++i)
            if (left[i] != right[i]) return std::int32_t(left[i]) - std::int32_t(right[i]);
        return static_cast<std::int32_t>(left.size()) - static_cast<std::int32_t>(right.size());
    }
    case Function::trim: case Function::trim_left: case Function::trim_right: {
        if (std::holds_alternative<NilString>(arguments[0])) throw runtime_error(RuntimeError::nil_reference,location);
        auto text = std::u16string_view(string_text(arguments[0]));
        if (function != Function::trim_right) while (!text.empty() && text.front() == u' ') text.remove_prefix(1);
        if (function != Function::trim_left) while (!text.empty() && text.back() == u' ') text.remove_suffix(1);
        return std::u16string(text);
    }
    case Function::left_str: case Function::right_str: {
        const auto& text = string_text(arguments[0]);
        const auto count = std::get<std::int32_t>(arguments[1]);
        if (count <= 0) return std::u16string{};
        const auto length = std::min(text.size(), static_cast<std::size_t>(count));
        return text.substr(function == Function::left_str ? 0 : text.size() - length, length);
    }
    case Function::reverse_string: {
        if (std::holds_alternative<NilString>(arguments[0])) throw runtime_error(RuntimeError::nil_reference,location);
        auto text = string_text(arguments[0]);
        std::size_t start = 0, length = text.size();
        if (arguments.size() == 3) {
            const auto index = std::get<std::int32_t>(arguments[1]), count = std::get<std::int32_t>(arguments[2]);
            if (index < 1 || count < 0 || static_cast<std::size_t>(index - 1) > text.size()
                || static_cast<std::size_t>(count) > text.size() - static_cast<std::size_t>(index - 1))
                throw runtime_error(RuntimeError::string_slice, location);
            start = static_cast<std::size_t>(index - 1); length = static_cast<std::size_t>(count);
        }
        std::reverse(text.begin() + static_cast<std::ptrdiff_t>(start), text.begin() + static_cast<std::ptrdiff_t>(start + length));
        return text;
    }
    default: return std::nullopt;
    }
}

std::optional<Value> mutate_text(Function function,std::span<const Value> arguments,SourceLocation location,Context& context,const std::shared_ptr<Cell>& target){
    if(function==Function::string_slice_assignment)return abc::string_slice_assignment(arguments,location,context.options,target);
    if(function==Function::read_short_string)return context.console.read_short_string(std::get<std::int32_t>(arguments[1]),location);
    if(function==Function::read_short_string_from_file)return text_read_short_string(text_file(arguments[0],location),std::get<std::int32_t>(arguments[2]),location);
    constexpr std::size_t limit=1'048'576;
    if(function==Function::resize_short_string){
        const auto requested=std::get<std::int32_t>(arguments[1]);
        if(requested<0)throw runtime_error(RuntimeError::string_length,location);
        if(requested==0)return std::u16string{};
        if(std::holds_alternative<NilString>(arguments[0]))throw runtime_error(RuntimeError::nil_reference,location);
        const auto& original=string_text(arguments[0]);
        const auto length=static_cast<std::size_t>(requested);
        if(length<original.size())return original.substr(0,length);
        if(length==original.size())return {};
        const auto target=std::min(requested,std::get<std::int32_t>(arguments[2]));
        if(target<0 || static_cast<std::size_t>(target)<original.size())throw runtime_error(RuntimeError::string_length,location);
        if(static_cast<std::size_t>(target)>limit)throw runtime_error(RuntimeError::string_limit,location);
        auto result=original;
        result.resize(static_cast<std::size_t>(target),u' ');
        return result;
    }
    if(function==Function::insert_short_string){
        const auto index=std::max(1,std::get<std::int32_t>(arguments[2]));
        const auto capacity=std::get<std::int32_t>(arguments[3]);
        if(index>capacity)return {};
        if(std::holds_alternative<NilString>(arguments[0]) || std::holds_alternative<NilString>(arguments[1]))
            throw runtime_error(RuntimeError::nil_reference,location);
        const auto& insert=string_text(arguments[0]);
        const auto& text=string_text(arguments[1]);
        const auto position=std::min(text.size(),static_cast<std::size_t>(index-1));
        const auto length=std::min(static_cast<std::size_t>(capacity),text.size()+insert.size());
        if(length>limit)throw runtime_error(RuntimeError::string_limit,location);
        std::u16string result;
        result.reserve(length);
        const auto append=[&](std::u16string_view part){result.append(part.substr(0,length-result.size()));};
        const std::u16string_view original=text;
        append(original.substr(0,position));
        append(insert);
        append(original.substr(position));
        return result;
    }
    return invoke_text(function,arguments,location);
}
} // namespace abc::stdlib

namespace abc {
Value parse_framework_float(Type type,const Value& input,const NumberFormatSettings& format,SourceLocation location) {
    if(type!=Type::single && type!=Type::real)throw runtime_error(RuntimeError::invalid_bytecode,location);
    if(std::holds_alternative<NilString>(input))
        throw Error("E_ARGUMENT",location,"String cannot be nil (parameter: s)","Строка не может быть nil (параметр s)");
    const auto& text=string_text(input);
    try {
        if(type==Type::single)return stdlib::parse_decimal<float>(text,format.decimal,0,location,true,&format);
        return stdlib::parse_decimal<double>(text,format.decimal,0,location,true,&format);
    } catch(const Error& failure) {
        if(failure.code!="E_FORMAT")throw;
        const auto trimmed=stdlib::number_text(text,true);
        if(type==Type::single) {
            if(trimmed==format.nan)return -std::numeric_limits<float>::quiet_NaN();
            if(trimmed==format.positive_infinity)return std::numeric_limits<float>::infinity();
            if(trimmed==format.negative_infinity)return -std::numeric_limits<float>::infinity();
        } else {
            if(trimmed==format.nan)return -std::numeric_limits<double>::quiet_NaN();
            if(trimmed==format.positive_infinity)return std::numeric_limits<double>::infinity();
            if(trimmed==format.negative_infinity)return -std::numeric_limits<double>::infinity();
        }
        throw;
    }
}
std::optional<Value> try_framework_float(Type type,const Value& input,const NumberFormatSettings& format,SourceLocation location) {
    if(std::holds_alternative<NilString>(input))return std::nullopt;
    try{return parse_framework_float(type,input,format,location);}
    catch(const Error& failure){if(failure.code=="E_FORMAT" || failure.code=="E_OVERFLOW")return std::nullopt;throw;}
}
}
