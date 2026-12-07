#include "drawing_color.hpp"
#include "runtime_values.hpp"
#include <bit>
#include <charconv>

namespace abc {
namespace {
struct PaletteEntry {std::string_view key;std::uint32_t argb;std::u16string_view name;std::uint16_t known;};
constexpr PaletteEntry palette[]{
#include "drawing_palette.inc"
};
std::uint32_t packed(std::span<const Value> fields){
    std::uint32_t result=0;
    for(unsigned n=0;n<4;++n)result=(result<<8U)|std::get<std::uint8_t>(fields[n]);
    return result;
}
std::u16string decimal(unsigned value){
    char text[12];const auto end=std::to_chars(text,text+sizeof text,value).ptr;
    return std::u16string(text,end);
}
}
std::optional<DrawingNamedColor> drawing_named_color(std::string_view name){
    if(name.empty())return {};
    for(const auto& item:palette)if(item.key==name)return DrawingNamedColor{item.argb,item.name};
    return {};
}
std::optional<DrawingNamedColor> drawing_static_color(std::string_view name){
    for(const auto& item:palette){
        if(item.name.size()!=name.size())continue;
        bool matches=true;
        for(std::size_t n=0;n<name.size();++n){
            const auto c=item.name[n];const auto lower=c>=u'A' && c<=u'Z' ? c+32 : c;
            if(lower!=static_cast<unsigned char>(name[n])){matches=false;break;}
        }
        if(matches)return DrawingNamedColor{item.argb,item.name};
    }
    return {};
}
std::uint32_t drawing_color_argb(const Aggregate& value){
    std::uint32_t result=0;
    for(unsigned n=0;n<4;++n)result=(result<<8U)|std::get<std::uint8_t>(value.items[n]->value);
    return result;
}
std::uint32_t drawing_color_hash(const Aggregate& value){
    const auto flags=static_cast<std::uint16_t>(std::get<std::int32_t>(value.items[4]->value));
    const auto state=std::uint32_t(flags)|(std::uint32_t(flags)<<16U);
    if(flags&1){
        const auto& name=string_text(value.items[5]->value);
        for(const auto& item:palette)if(item.name==name){
            const auto known=std::uint32_t(item.known);return state^known^(known<<16U);
        }
        return state;
    }
    return state^drawing_color_argb(value);
}
Value drawing_color_info(std::span<const Value> args,SourceLocation at){
    if(args.size()==2){
        const auto value=std::get<std::int32_t>(args[0]),channel=std::get<std::int32_t>(args[1]);
        if(channel<0 || channel>3)throw runtime_error(RuntimeError::invalid_bytecode,at);
        if(value<0 || value>255){
            constexpr std::string_view names[]{"alpha","red","green","blue"};
            const auto name=std::string(names[channel]),text=std::to_string(value);
            throw Error("E_ARGUMENT",at,"Value of '"+text+"' is not valid for '"+name+"'. '"+name+"' should be greater than or equal to 0 and less than or equal to 255.",
                "Значение '"+text+"' недопустимо для '"+name+"'. '"+name+"' должно быть больше или равно 0 и меньше или равно 255.");
        }
        return static_cast<std::uint8_t>(value);
    }
    if(args.size()!=4 && args.size()!=6)throw runtime_error(RuntimeError::invalid_bytecode,at);
    const auto value=packed(args);
    if(args.size()==4)return std::bit_cast<std::int32_t>(value);
    if(std::get<std::int32_t>(args[4])&1)return args[5];
    char text[9];const auto end=std::to_chars(text,text+sizeof text,value,16).ptr;
    return std::u16string(text,end);
}
std::u16string drawing_color_text(const Aggregate& value){
    const auto flags=std::get<std::int32_t>(value.items[4]->value);
    if(!flags)return u"Color [Empty]";
    if(flags&1)return u"Color ["+string_text(value.items[5]->value)+u"]";
    std::u16string result=u"Color [A=";
    constexpr std::u16string_view labels[]{u"",u", R=",u", G=",u", B="};
    for(unsigned n=0;n<4;++n){result+=labels[n];result+=decimal(std::get<std::uint8_t>(value.items[n]->value));}
    return result+u"]";
}
std::u16string media_color_text(const Aggregate& value){
    constexpr char16_t digits[]=u"0123456789ABCDEF";
    std::u16string result=u"#00000000";
    for(unsigned n=0;n<4;++n){const auto channel=std::get<std::uint8_t>(value.items[n]->value);
        result[1+n*2]=digits[channel>>4];result[2+n*2]=digits[channel&15];}
    return result;
}
}
