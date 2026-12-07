#include "abc/core.hpp"
#include "../src/linked.hpp"
#include "../src/random.hpp"
#include "../src/school.hpp"
#include "../src/runtime_values.hpp"
#include "../src/sequences.hpp"
#include "../src/real_range.hpp"
#include "../src/generators.hpp"
#include "../src/array_views.hpp"
#include "../src/matrix_operations.hpp"
#include "../src/array_operations.hpp"
#include "../src/collection_operations.hpp"
#include "../src/list_operations.hpp"
#include "../src/timing.hpp"
#include "../src/file_encoding.hpp"
#include "../src/enumeration.hpp"
#include "../src/comparable.hpp"
#include "../src/compound.hpp"
#include "../src/hash_set.hpp"
#include "../src/ordinal_range.hpp"
#include "../src/real_interval.hpp"
#include "../src/random_sequence.hpp"
#include "../src/directory_sequence.hpp"
#include "../src/file_names.hpp"
#include "../src/environment.hpp"
#include "../src/stdlib.hpp"
#include "../src/type_names.hpp"
#include "../src/disk_space.hpp"
#include "../src/new_set.hpp"
#include "../src/print.hpp"
#include "../src/constant.hpp"
#include <cmath>
#include "../src/file_reader.hpp"
#include "../src/file_lines.hpp"
#include "../src/files.hpp"
#include "../src/cp1251.hpp"

#include <iostream>
#include <cstdlib>
#include <array>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <limits>
#include <numeric>
#include <sstream>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#ifdef __linux__
#include <sys/stat.h>
#endif

namespace {
int failures = 0;
int checks = 0;
bool trace_tests() {
#ifdef _WIN32
    return GetEnvironmentVariableW(L"ABC_TEST_TRACE",nullptr,0)>0;
#else
    const auto* value=std::getenv("ABC_TEST_TRACE");return value && *value;
#endif
}

void require(bool condition, std::string_view description) {
    ++checks;
    if (!condition) { ++failures; std::cerr << "FAIL: " << description << '\n'; }
}

std::string run(std::string_view source, std::string input = "", abc::ExecutionOptions options = {}) {
    if(trace_tests())std::cerr<<"RUN "<<source.substr(0,160)<<'\n';
    auto program = abc::compile(source);
    std::istringstream in(input);
    std::ostringstream out;
    abc::execute(program, in, out, options);
    return out.str();
}

void result(std::string_view source, std::string_view expected, std::string input = "",abc::ExecutionOptions options = {}) {
    try { require(run(source, std::move(input),std::move(options)) == expected, source); }
    catch (const std::exception& error) { require(false, std::string(source) + " -> " + error.what()); }
}

template<class F> void error(F action, std::string_view code, std::string_view source = {}) {
    if(trace_tests())std::cerr<<"EXPECT "<<code<<' '<<source.substr(0,160)<<'\n';
    const auto context=source.empty() ? std::string{} : " in "+std::string(source);
    try { action(); require(false, std::string("Expected ") + std::string(code)+context); }
    catch (const abc::Error& caught) { require(caught.code == code, std::string("Expected ") + std::string(code) + ", got " + caught.code+context); }
    catch (const std::exception& caught) { require(false, caught.what()); }
}

void compile_error(std::string_view source, std::string_view code) {
    error([&] { (void)abc::compile(source); }, code,source);
}

void runtime_error(std::string_view source, std::string_view code) {
    error([&] { (void)run(source); }, code,source);
}

void native_locale_configuration() {
    result("begin Writeln(PABCExtensions.GetCurrentLocale,'|',PABCExtensions.GetTranslation('ru!!en'));end.","ru|ru\n");
    result("begin __CONFIG__['locale']:=42;Writeln(GetCurrentLocale=nil,'|',GetTranslation('ru!!en'));end.","True|ru\n");
    result("begin var text:string:=nil;__CONFIG__['locale']:=text;Writeln(GetCurrentLocale=nil);end.","True\n");
    result("begin __CONFIG__['locale']:=Arr(1,2);Writeln(GetCurrentLocale=nil);end.","True\n");
    result("function GetTranslation(s:string):string:=s+'!';begin Writeln(GetTranslation('user'));end.","user!\n");
    runtime_error("uses PABCExtensions;begin var text:string:=nil;Writeln(GetTranslation(text));end.","E_NIL");
    runtime_error("begin __CONFIG__:=nil;Writeln(GetCurrentLocale);end.","E_NIL");
    compile_error("begin Writeln(PABCSystem.GetCurrentLocale);end.","E_NAME");
    compile_error("begin Writeln(GetTranslation(42));end.","E_TYPE");
    compile_error("begin Writeln(GetCurrentLocale('en'));end.","E_TYPE");
    compile_error("begin var f:integer->string:=GetTranslation;end.","E_TYPE");
    compile_error("begin __CONFIG__:=new Dictionary<string,string>;end.","E_TYPE");
}

void native_slice_helpers() {
    for(const auto& [locals,arguments,english,russian]:{
        std::tuple{"var a:=-1;var b:=9;","0,8,a,b,0","The step parameter must be not equal to 0","Параметр step не может быть равен 0"},
        std::tuple{"var a:=-1;var b:=9;","0,8,a,b,1","The from parameter out of bounds","Параметр from за пределами диапазона"},
        std::tuple{"var a:=1;var b:=9;","0,8,a,b,1","The to parameter out of bounds","Параметр to за пределами диапазона"},
        std::tuple{"var a:=-1;var b:=9;","1,8,a,b,1","The to parameter out of bounds","Параметр to за пределами диапазона"},
        std::tuple{"var a:=-1;var b:=9;","2,8,a,b,1","The from parameter out of bounds","Параметр from за пределами диапазона"}}){
        // The oracle records ArgumentException before either var bound is changed.
        const auto source=std::string("begin ")+locals+"Writeln(CheckAndCorrectFromToAndCalcCountForSystemSlice("+arguments+"));end.";
        try{(void)run(source);require(false,"Expected slice bounds failure");}
        catch(const abc::Error& caught){require(caught.code=="E_ARGUMENT" && std::string(caught.what())==english && caught.russian==russian,
            "Slice argument checks retain source order and both languages");}
    }
    for(const auto source:{
        "begin var a:=0;CorrectFromTo(3,8,a,1,1);end.",
        "begin var a:int64:=0;var b:=0;CorrectFromTo(3,8,a,b,1);end.",
        "begin var a:=0;CorrectFromTo(3,8,a,a);end.",
        "begin var f:integer->integer:=CorrectFromTo;end."})compile_error(source,"E_TYPE");
    for(const auto source:{
        "begin\n Writeln(GetTranslation('ok'));\n var text:string:=nil;\n Writeln(GetTranslation(text));\nend.",
        "begin\n var a:=0;var b:=8;Writeln(CheckAndCorrectFromToAndCalcCountForSystemSlice(0,8,a,b,1));\n a:=-1;\n Writeln(CheckAndCorrectFromToAndCalcCountForSystemSlice(0,8,a,b,1));\nend.",
        "begin\n var translateText:string->string:=GetTranslation;\n var text:string:=nil;\n Writeln(translateText(text));\nend.",
        "begin\n Writeln(GetCurrentLocale);\n __CONFIG__:=nil;\n Writeln(GetTranslation('text'));\nend."}){
        try{(void)run(source);require(false,"Expected standard helper failure");}
        catch(const abc::Error& caught){require(caught.location.line==4,"Native standard routine reports the current external call site");}
    }
}

void native_safe_formatting() {
    runtime_error("begin var message:string:=nil;Writeln(FormatSafe(message,new Object[0]));end.","E_NIL");
    runtime_error("begin Writeln(FormatSafe('{0:C2}',new Object[1](42)));end.","E_UNSUPPORTED");
    for(const auto source:{
        "begin Writeln(FormatSafe('x'));end.",
        "begin Writeln(FormatSafe('x',42));end.",
        "begin Writeln(FormatSafe(42,new Object[0]));end.",
        "begin var f:integer->string:=FormatSafe;end."})compile_error(source,"E_TYPE");
    const auto looping="type C=class public function ToString:string;override;begin while true do begin end;end;end;begin Writeln(FormatSafe('{0}',new Object[1](new C)));end.";
    abc::ExecutionOptions limits;limits.instruction_limit=200;
    error([&]{(void)run(looping,"",limits);},"E_LIMIT");
    limits.instruction_limit=10000;unsigned polls=0;limits.cancelled=[&]{return ++polls>150;};
    error([&]{(void)run(looping,"",limits);},"E_CANCELLED");
    try{(void)run("begin\n Writeln(FormatSafe('ok',new Object[0]));\n __CONFIG__:=nil;\n Writeln(FormatSafe('again',new Object[0]));\nend.");require(false,"Expected nil configuration failure");}
    catch(const abc::Error& caught){require(caught.code=="E_NIL" && caught.location.line==4,"FormatSafe translation failures keep the external call site");}
    auto program=abc::compile("begin var words:=new string[0];Writeln(FormatSafe('ok',new Object[0]));end.");
    abc::Type strings=abc::Type::invalid;
    for(std::size_t i=0;i<program.types.size();++i)if(program.types[i].kind==abc::CompoundKind::array && program.types[i].element==abc::Type::string)
        strings=static_cast<abc::Type>(64+i);
    bool changed=false;
    for(auto& routine:program.routines)for(auto& instruction:routine.code)
        if(instruction.op==abc::Op::encoding_call && program.types[static_cast<unsigned>(instruction.type)-64U].kind==abc::CompoundKind::string_builder){
            instruction.operand=(instruction.operand&255U)|(static_cast<std::size_t>(strings)<<8U);changed=true;
        }
    require(changed && strings!=abc::Type::invalid,"FormatSafe exposes a verified native object-array operation");
    error([&]{abc::verify(program);},"E_BYTECODE");
}

void typed_encoding_language() {
    result("uses System.Text;begin Writeln(Encoding.UTF8.CodePage,' ',Encoding.Unicode.CodePage,' ',Encoding.BigEndianUnicode.CodePage,' ',Encoding.UTF32.CodePage,' ',Encoding.ASCII.CodePage);end.","65001 1200 1201 12000 20127\n");
    result("begin var e:Encoding:=Encoding.GetEncoding(1251);var b:array of byte:=e.GetBytes('Привет');Writeln(b);Writeln(e.GetString(b));end.","[207,240,232,226,229,242]\nПривет\n");
    result("begin var e:System.Text.Encoding:=System.Text.Encoding.GetEncoding('WINDOWS-1251');Writeln(e.CodePage,' ',e.GetString(e.GetBytes('А')));end.","1251 А\n");
    result("type E=Encoding;begin var e:=E.UTF8;var b:=e.GetBytes('🌍');var c:array of char:=e.GetChars(b);Writeln(b,' ',c.Length,' ',c.JoinToString);end.","[240,159,140,141] 2 🌍\n");
    result("begin Writeln(Encoding.UTF8.GetPreamble,' ',Encoding.Unicode.GetPreamble(),' ',Encoding.GetEncoding(1251).GetPreamble);end.","[239,187,191] [255,254] []\n");
    result("begin var e:=Encoding.GetEncoding('utf-32be');Writeln(e.CodePage,' ',e.GetBytes('А🌍'));end.","12001 [0,0,4,16,0,1,243,13]\n");
    result("begin var chars:=Arr('А','я');var e:=Encoding.GetEncoding(1251);Writeln(e.GetBytes(chars),' ',e.GetString(e.GetBytes(chars)));end.","[192,255] Ая\n");
    result("begin Writeln(Encoding.GetEncoding(1251).GetBytes('àＡ界🌍'),' ',Encoding.ASCII.GetBytes('àＡ界🌍'));end.","[97,65,63,63,63] [63,63,63,63,63]\n");
    result("begin var b:=Arr(byte(237),byte(160),byte(128));Writeln(Encoding.UTF8.GetString(b).Length);end.","3\n");
    result("begin var e:=Encoding.UTF8;Writeln(e=Encoding.GetEncoding(65001),' ',e=Encoding.Unicode,' ',default(Encoding)=nil);var a:=new Encoding[2];Writeln(a[0]=nil);end.","True False True\nTrue\n");
    result("function E:Encoding;begin Result:=Encoding.UTF8;end;begin var f:(array of byte)->string:=b->E().GetString(b);Writeln(f(E().GetBytes('abc')));end.","abc\n");
    for(const auto source:{"begin var e:Encoding;Writeln(e.CodePage);end.","begin var e:Encoding;Writeln(e.GetBytes('x'));end.","begin var s:string:=nil;Encoding.UTF8.GetBytes(s);end.","begin var b:array of byte;Encoding.UTF8.GetString(b);end.","begin var c:array of char;Encoding.UTF8.GetBytes(c);end.","begin Encoding.GetEncoding(nil);end."})runtime_error(source,"E_NIL");
    for(const auto source:{"begin Writeln('NEVER');Encoding.UTF8.GetBytes(1);end.","begin Encoding.UTF8.GetString(Arr(1));end.","begin var n:integer:=Encoding.UTF8;end.","begin Encoding.UTF8.CodePage:=1;end.","begin Encoding.UTF8();end.","begin Encoding.UTF8.CodePage();end.","begin Encoding.GetEncoding(True);end.","begin Encoding.UTF8.GetBytes(nil);end.","begin var e:=new Encoding;end."})compile_error(source,"E_TYPE");
    result("type Box=class encoding:Encoding:=System.Text.Encoding.UTF8;function Text:string;begin Result:=encoding.GetString(encoding.GetBytes('abc'));end;end;begin Writeln(new Box.Text);end.","abc\n");
    result("function Encoding:System.Text.Encoding;begin Result:=System.Text.Encoding.UTF8;end;begin Writeln(Encoding.GetString(Encoding.GetBytes('abc')));end.","abc\n");
    result("begin Writeln(Encoding.GetEncoding(1252).CodePage);end.","1252\n");runtime_error("begin Encoding.GetEncoding('missing');end.","E_ENCODING");
    {
        const auto p=abc::compile("function Arg:string;begin Write('ARG');Result:='x';end;begin var e:Encoding;e.GetBytes(Arg());end.");std::istringstream in;std::ostringstream out;error([&]{abc::execute(p,in,out);},"E_NIL");require(out.str()=="ARG","Encoding receiver is checked for nil after argument effects");
    }
    auto p=abc::compile("begin var e:=Encoding.UTF8;Writeln(e.GetString(e.GetBytes('abc')));end.");const auto owner=std::find_if(p.types.begin(),p.types.end(),[](const auto& t){return t.kind==abc::CompoundKind::encoding;})-p.types.begin();
    require(static_cast<std::size_t>(owner)<p.types.size() && p.types[owner].element!=p.types[owner].key,"Encoding metadata retains separate exact byte and char array types");
    for(int kind=0;kind<5;++kind){auto bad=p;if(kind==0)bad.types[owner].key=abc::Type::integer;if(kind==1)bad.types[owner].fields.push_back({"fake",abc::Type::integer});for(auto& op:bad.code)if(op.op==abc::Op::encoding_call){if(kind==2)op.type=abc::Type::integer;if(kind==3)op.operand=999;if(kind==4 && op.operand==2){op.op=abc::Op::make_default;op.operand=1;}}error([&]{abc::verify(bad);},"E_BYTECODE");}
}

void native_sequence_disposal() {
    const auto program=abc::compile("begin var s:sequence of integer;var r:sequence of real;end.");
    const auto integer=static_cast<abc::Type>(64+std::distance(program.types.begin(),std::find_if(program.types.begin(),program.types.end(),[](const auto& t){return t.kind==abc::CompoundKind::sequence && t.element==abc::Type::integer;})));
    const auto real=static_cast<abc::Type>(64+std::distance(program.types.begin(),std::find_if(program.types.begin(),program.types.end(),[](const auto& t){return t.kind==abc::CompoundKind::sequence && t.element==abc::Type::real;})));
    abc::Values values{program,4096};const abc::ExecutionOptions options;
    auto prototype=abc::sequence_repeat(values,integer,3,std::int32_t{7});
    auto outer=abc::sequence_slice(values,integer,prototype,abc::SequenceSlice::take,2,options);
    auto lease=abc::sequence_begin(values,outer);
    require(abc::sequence_resume(values,lease,0,options),"Cursor lease starts an actual nested traversal");
    auto state=lease->sequence->slice;auto inner=state->iterator;
    require(inner && !inner->sequence->disposed && !prototype->sequence->started,"Inner cursor is independent from its input prototype");
    lease.reset();
    require(inner->sequence->disposed && !state->iterator,"Releasing an outer cursor lease closes retained inner cursor state");
    require(!prototype->sequence->disposed && !outer->sequence->disposed,"Disposal preserves enumerable prototypes");
    require(!abc::sequence_resume(values,inner,1,options),"MoveNext after disposal returns false");
    abc::sequence_dispose(inner);abc::sequence_dispose(inner);
    require(abc::sequence_known_length(inner,{})==0,"Disposed cursors report no remaining known elements");
    auto again=abc::sequence_begin(values,outer);require(abc::sequence_resume(values,again,0,options) && std::get<std::int32_t>(abc::sequence_at(values,again,0,options))==7,"A disposed traversal does not prevent restarting its enumerable");
    auto range=abc::sequence_range_real(values,real,0,1,0.25);auto range_cursor=abc::sequence_begin(values,range);
    abc::sequence_dispose(range_cursor);auto range_again=abc::sequence_begin(values,range_cursor);
    require(abc::sequence_resume(values,range_again,0,options) && std::get<double>(abc::sequence_at(values,range_again,0,options))==0,"Range descriptors survive cursor disposal and can be cloned again");
    auto bytecode=abc::compile("begin foreach var n in Range(1,3).Take(2) do begin Writeln(n);break;end;end.");
    require(std::any_of(bytecode.code.begin(),bytecode.code.end(),[](const auto& op){return op.op==abc::Op::sequence_dispose;}),"Lazy foreach emits explicit cleanup for normal completion and break");
    for(auto& op:bytecode.code)if(op.op==abc::Op::sequence_dispose){op.type=abc::Type::integer;break;}
    error([&]{abc::verify(bytecode);},"E_BYTECODE");
    result("function F:integer;begin foreach var x in Range(1,3).Where(n->True) do Exit(x);Result:=0;end;begin Writeln(F);end.","1\n");
    result("begin foreach var x in Range(1,2) do begin foreach var y in Range(3,4).Take(1) do begin Write(x,y,' ');break;end;end;end.","13 23 ");
}

void default_encoding_language() {
    result("begin Writeln(DefaultEncoding.CodePage,' ',DefaultEncoding=Encoding.GetEncoding(1251));DefaultEncoding:=Encoding.UTF8;Writeln(PABCSystem.DefaultEncoding.CodePage);end.","1251 True\n65001\n");
    result("var initial:Encoding:=DefaultEncoding;begin Writeln(initial.CodePage);end.","1251\n");
    result("procedure Change(var e:Encoding);begin e:=Encoding.Unicode;end;begin Change(DefaultEncoding);Writeln(DefaultEncoding.CodePage);end.","1200\n");
    result("begin var DefaultEncoding:=7;Writeln(DefaultEncoding,' ',PABCSystem.DefaultEncoding.CodePage);end.","7 1251\n");
    result("function DefaultEncoding:integer:=8;begin Writeln(DefaultEncoding,' ',PABCSystem.DefaultEncoding.CodePage);end.","8 1251\n");
    result("type C=class DefaultEncoding:integer:=9;function F:integer:=DefaultEncoding;end;begin Writeln(new C.F);end.","9\n");
    result("procedure Change;begin DefaultEncoding:=Encoding.ASCII;end;begin Change;Writeln(DefaultEncoding.CodePage);end.","20127\n");
    result("begin DefaultEncoding:=nil;Writeln(DefaultEncoding=nil);end.","True\n");
    compile_error("begin Writeln('NEVER');DefaultEncoding:=1251;end.","E_TYPE");
    compile_error("begin var f:Text;Reset(f,nil);end.","E_TYPE");
    auto program=abc::compile("begin Writeln(DefaultEncoding.CodePage);end.");
    for(unsigned n=0;n<3;++n){auto bad=program;if(n==0)bad.default_encoding=bad.locals.size();if(n==1)bad.locals[*bad.default_encoding].global=false;if(n==2)bad.locals[*bad.default_encoding].type=abc::Type::string;error([&]{abc::verify(bad);},"E_BYTECODE");}
}

void incremental_text_decoding() {
    using K=abc::TextEncodingKind;
    struct Golden{K kind;std::string bytes;std::u16string text;bool bom=false;};
    const std::vector<Golden> cases{
        {K::utf8,"A\xf0\x9f\x8c\x8d" "Z",u"A🌍Z"},
        {K::utf8,"\xed\xa0\x80",u"\ufffd\ufffd\ufffd"},
        {K::utf8,"\xe1\x80" "A",u"\ufffdA"},
        {K::utf8,"\xf0\x90\x80",u"\ufffd"},
        {K::utf8,"\xe0\x80\x80",u"\ufffd\ufffd\ufffd"},
        {K::utf8,"\xf4\x90\x80\x80",u"\ufffd\ufffd\ufffd\ufffd"},
        {K::utf8,"\xe2\x82\xac\xc2\xa3",u"€£"},
        {K::utf16_le,std::string("\x2f\x04\x3c\xd8\x0d\xdf",6),u"Я🌍"},
        {K::utf16_be,std::string("\x04\x2f\xd8\x3c\xdf\x0d",6),u"Я🌍"},
        {K::utf16_le,std::string("\0\xd8x",3),u"\ufffd\ufffd"},
        {K::utf32_be,std::string("\0\0\x04\x2f\0\x01\xf3\x0d",8),u"Я🌍"},
        {K::utf32_le,std::string("\x2f\x04\0\0\x0d\xf3\x01\0",8),u"Я🌍"},
        {K::utf32_le,std::string("\0\0\x11\0x",5),u"\ufffd\ufffd"},
        {K::windows1251,"\xcf\xf0\xe8\xe2\xe5\xf2",u"Привет"},
        {K::ascii,"A\xffZ",u"A?Z"},
        {K::windows1251,"\xef\xbb\xbf" "Я🌍",u"Я🌍",true},
        {K::windows1251,std::string("\xff\xfe\0\0\x2f\x04\0\0",8),u"Я",true},
        {K::utf16_le,std::string("\xff\xfe\0\0",4),std::u16string(1,0),true},
    };
    for(const auto& sample:cases)for(std::size_t chunk=1;chunk<=9;++chunk) {
        abc::TextDecoder decoder({sample.kind,sample.bom,false},sample.bom);std::u16string result;
        for(std::size_t i=0;i<sample.bytes.size();i+=chunk)result+=decoder.decode(std::string_view(sample.bytes).substr(i,chunk),false,{});
        result+=decoder.decode({},true,{});result+=decoder.decode({},true,{});
        require(result==sample.text,"Incremental codec preserves independent Unicode/invalid-unit/BOM goldens across arbitrary blocks");
    }
    for(const auto kind:{K::utf8,K::utf16_le,K::utf16_be,K::utf32_le,K::utf32_be}) {
        const std::u16string text(u"Я🌍\r\n\0Z",7);
        const auto bytes=abc::encode_text_bytes(text,{kind,true,false},{});
        for(std::size_t chunk=1;chunk<=7;++chunk) {
            abc::TextDecoder decoder({kind,false,true},false);std::u16string decoded;
            for(std::size_t i=0;i<bytes.size();i+=chunk)decoded+=decoder.decode(std::string_view(bytes).substr(i,chunk),false,{});
            decoded+=decoder.decode({},true,{});require(decoded==text,"Incremental strict Unicode conversion retains scalar/surrogate/line boundaries");
        }
    }
    {abc::TextDecoder strict({K::utf8,false,true},false);strict.decode("\xe1\x80",false,{});error([&]{strict.decode({},true,{});},"E_ENCODING");}
    {abc::TextDecoder limited({K::windows1251,false,false},false);limited.decode(std::string(1'048'576,'a'),false,{});error([&]{limited.decode("a",true,{});},"E_LIMIT");}
}

void native_text_encoding_codecs() {
    using K=abc::TextEncodingKind;
    auto decode=[](std::string_view bytes,abc::TextEncoding encoding,bool detect=false){return abc::decode_text_bytes(bytes,encoding,detect,{});};
    auto encode=[](std::u16string_view text,abc::TextEncoding encoding){return abc::encode_text_bytes(text,encoding,{});};
    const auto text=u"Пр🌍";
    const std::array<std::pair<K,std::string>,5> goldens{{
        {K::utf8,std::string{"\xd0\x9f\xd1\x80\xf0\x9f\x8c\x8d",8}},
        {K::utf16_le,std::string{"\x1f\x04\x40\x04\x3c\xd8\x0d\xdf",8}},
        {K::utf16_be,std::string{"\x04\x1f\x04\x40\xd8\x3c\xdf\x0d",8}},
        {K::utf32_le,std::string{"\x1f\x04\0\0\x40\x04\0\0\x0d\xf3\x01\0",12}},
        {K::utf32_be,std::string{"\0\0\x04\x1f\0\0\x04\x40\0\x01\xf3\x0d",12}}
    }};
    for(const auto& [kind,bytes]:goldens) {
        const abc::TextEncoding encoding{kind,true,true};const std::string mark(abc::text_encoding_preamble(encoding));
        require(encode(text,encoding)==bytes,"Encoding.GetBytes semantics exclude the preamble even when configured to emit one");
        require(decode(bytes,encoding)==text && decode(mark+bytes,encoding)==std::u16string(u"\ufeff")+text,"Encoding.GetString decodes raw bytes and preserves a BOM as data");
        require(decode(mark+bytes,encoding,true)==text,"File decoding removes its selected preamble");
        require(decode(mark+bytes,{K::windows1251,false,false},true)==text,"BOM detection overrides an unrelated selected encoding");
        require(encode(std::u16string{0xd800},{kind,false,false})==encode(u"\ufffd",{kind,false,true}),"Malformed UTF-16 input replaces one isolated surrogate for Unicode encoders");
        error([&]{(void)encode(std::u16string{0xd800},{kind,false,true});},"E_ENCODING");
    }
    require(decode(std::string_view{"\xff\xfe\0\0\x41\0",6},{K::utf16_le,true,true},true)==std::u16string{0,65},"A selected UTF-16LE preamble takes priority over longer auto-detected signatures");
    require(decode(std::string_view{"\xff\xfe\0\0\x41\0",6},{K::utf16_le,false,false},true)==u"\ufffd","Without its configured preamble, UTF-32LE detection wins the shared prefix");
    require(decode(std::string_view{"\xed\xa0\x80",3},{K::utf8,false,false})==std::u16string(3,0xfffd),"Modern Unicode maximal-subpart replacement for UTF-8 encoded surrogates");
    require(decode(std::string_view{"\xe1\x80" "A",3},{K::utf8,false,false})==u"\ufffdA","UTF-8 replacement retains the next noncontinuation byte");
    require(decode(std::string_view{"\xf0\x90\x80",3},{K::utf8,false,false})==u"\ufffd","A truncated valid UTF-8 prefix is replaced once");
    require(decode(std::string_view{"\xe0\x80\x80",3},{K::utf8,false,false})==std::u16string(3,0xfffd),"Overlong UTF-8 does not merge invalid continuation bytes");
    for(const auto& [kind,bytes]:goldens) {
        (void)bytes;
        const auto malformed=kind==K::utf8 ? std::string(1,char(0xff)) : kind==K::utf16_le || kind==K::utf16_be ? std::string(1,'x') : std::string(3,'x');
        error([&]{(void)decode(malformed,{kind,false,true});},"E_ENCODING");
    }
    require(encode(u"Привет",{K::windows1251,false,false})==std::string{"\xcf\xf0\xe8\xe2\xe5\xf2",6},"Independent CP1251 string encoding golden");
    require(encode(u"àＡ界🌍",{K::windows1251,false,false})=="aA???","CP1251 best fit and two replacements for a surrogate pair match source Encoding");
    require(encode(u"àＡ界🌍",{K::ascii,false,false})=="?????","ASCII has no best fit and preserves replacement count per UTF-16 unit");
    require(decode(std::string_view{"A\xff",2},{K::ascii,false,false})==u"A?","ASCII byte replacement uses question mark");
    error([&]{(void)decode(std::string(1,char(0xff)),{K::ascii,false,true});},"E_ENCODING");
    error([&]{(void)encode(u"à",{K::windows1251,false,true});},"E_ENCODING");
    error([&]{(void)encode(u"界",{K::ascii,false,true});},"E_ENCODING");
    error([&]{(void)encode(std::u16string(524289,u'a'),{K::utf16_le,false,false});},"E_LIMIT");
    error([&]{(void)decode(std::string(1'048'577,'a'),{K::utf8,false,false});},"E_LIMIT");
    error([&]{(void)encode(u"x",{static_cast<K>(999),false,false});},"E_ENCODING");
    try{(void)encode(std::u16string{0xdc00},{K::utf8,false,true});require(false,"Expected strict encoding diagnostic");}catch(const abc::Error& e){require(e.code=="E_ENCODING" && std::string_view(e.what())=="Invalid data for the selected encoding" && e.russian=="Некорректные данные для выбранной кодировки","Generic encoding failure is bilingual");}
}

void windows1251_standard_functions() {
    const auto fixtures=std::filesystem::path(abc::from_utf8(__FILE__)).parent_path()/"fixtures";
    auto load=[](const std::filesystem::path& file){std::ifstream input(file,std::ios::binary);return std::string(std::istreambuf_iterator<char>(input),{});};
    const auto decoded=load(fixtures/"cp1251-decode-reference.bin"),encoded=load(fixtures/"cp1251-encode-reference.bin");
    require(decoded.size()==512 && encoded.size()==65536,"Independent Windows CP1251 reference covers every byte and every single UTF-16 unit");
    if(decoded.size()==512 && encoded.size()==65536) {
        bool all_bytes=true,all_units=true,round_trip=true;
        for(unsigned value=0;value<256;++value){const auto expected=static_cast<unsigned char>(decoded[value*2])+(static_cast<unsigned char>(decoded[value*2+1])<<8);const auto character=abc::windows1251_character(static_cast<std::uint8_t>(value));all_bytes=all_bytes && character==expected;round_trip=round_trip && abc::windows1251_ordinal(character)==value;}
        for(unsigned value=0;value<65536;++value)all_units=all_units && abc::windows1251_ordinal(static_cast<char16_t>(value))==static_cast<unsigned char>(encoded[value]);
        require(all_bytes,"All 256 CP1251 decoding entries match independent Windows reference");require(all_units,"All 65536 separately encoded UTF-16 units match Windows best-fit and replacement behavior");require(round_trip,"Every decoded byte, including 0x98, round trips exactly");
    }
    result("begin Writeln(ChrWindows(192),' ',ChrWindows(255),' ',ChrAnsi(168));Writeln(OrdWindows('А'),' ',OrdWindows('я'),' ',OrdAnsi('ё'));end.","А я Ё\n192 255 184\n");
    result("begin var b:byte:=OrdWindows('Я');var c:char:=ChrWindows(b);Writeln(b,' ',c,' ',Ord(ChrWindows(152)));end.","223 Я 152\n");
    result("begin Writeln(OrdWindows('à'),' ',OrdWindows('Ａ'),' ',OrdWindows('界'),' ',OrdWindows(#55296));end.","97 65 63 63\n");
    result("begin Writeln(PABCSystem.ChrWindows(192),' ',PABCSystem.OrdWindows('я'),' ',PABCSystem.ChrAnsi(168),' ',PABCSystem.OrdAnsi('ё'));end.","А 255 Ё 184\n");
    result("begin var f:byte->char:=ChrWindows;var g:char->byte:=OrdWindows;Writeln(f(192),' ',g('я'));end.","А 255\n");
    result("function ChrWindows(n:integer):integer;begin Result:=n;end;begin Writeln(ChrWindows(192),' ',PABCSystem.ChrWindows(192));end.","192 А\n");
    compile_error("begin Writeln('NEVER');OrdWindows('abc');end.","E_TYPE");
    compile_error("begin Writeln('NEVER');ChrWindows(nil);end.","E_TYPE");
    runtime_error("begin var n:=256;Writeln(ChrWindows(byte(n)));end.","E_OVERFLOW");
    result("function Factory:byte->char;begin Result:=ChrWindows;end;begin var f:=Factory();Writeln(f(192));end.","А\n");
    result("begin var f:=PABCSystem.ChrWindows;Writeln(f(192));end.","А\n");
    result("begin var factory:()->byte->char:=()->ChrWindows;var f:=factory();Writeln(f(192));end.","А\n");
    result("begin var a:byte->char:=ChrWindows;var b:byte->char:=ChrWindows;var c:byte->char:=ChrAnsi;Writeln(a=b,' ',a=c);end.","False False\n");
    result("begin var a:=Arr(byte(192),byte(255));Writeln(a.Select(ChrWindows).JoinToString,' ',a.Select(PABCSystem.ChrWindows).JoinToString);end.","Ая Ая\n");
}

void unicode_file_decoding() {
    auto decode=[](std::string_view bytes){return abc::decode_file_bytes(bytes,{});};
    require(decode("hello")==u"hello" && decode("\xef\xbb\xbfhello")==u"hello","UTF-8 and its optional BOM retain existing file semantics");
    require(decode(std::string_view{"\xff\xfe\x1f\x04\x40\x04\x3c\xd8\x0d\xdf",10})==u"Пр🌍","Independent UTF-16LE golden bytes");
    require(decode(std::string_view{"\xfe\xff\x04\x1f\x04\x40\xd8\x3c\xdf\x0d",10})==u"Пр🌍","Independent UTF-16BE golden bytes");
    require(decode(std::string_view{"\xff\xfe\0\0\x1f\x04\0\0\x0d\xf3\x01\0",12})==u"П🌍","Independent UTF-32LE golden bytes and longer BOM priority");
    require(decode(std::string_view{"\0\0\xfe\xff\0\0\x04\x1f\0\x01\xf3\x0d",12})==u"П🌍","Independent UTF-32BE golden bytes");
    auto packed=[](std::initializer_list<std::uint32_t> values,unsigned width,bool big_endian) {
        std::string bytes;for(auto value:values)for(unsigned n=0;n<width;++n)bytes.push_back(static_cast<char>(value>>((big_endian ? width-1-n : n)*8)));return bytes;
    };
    for(bool big_endian:{false,true}) {
        const auto bom16=packed({0xfeff},2,big_endian),bom32=packed({0xfeff},4,big_endian);
        require(decode(bom16).empty() && decode(bom32).empty(),"BOM-only files are empty");
        require(decode(bom16+packed({0xfeff,0,0xffff},2,big_endian))==std::u16string{0xfeff,0,0xffff},"Only the leading BOM is stripped; NUL and noncharacters remain data");
        require(decode(bom16+packed({0xd800,0xd800,0xdc00,0xdc00,65,0xdbff},2,big_endian))==std::u16string{0xfffd,0xd800,0xdc00,0xfffd,65,0xfffd},"UTF-16 invalid isolated surrogates use replacement without losing valid pairs");
        require(decode(bom16+packed({0xd800},2,big_endian)+std::string(1,'x'))==std::u16string(2,0xfffd),"UTF-16 pending high surrogate and trailing byte each fall back");
        for(unsigned remainder=1;remainder<=3;++remainder) require(decode(bom32+packed({0x41,0x10ffff,0x110000,0xd800,0xffffffffU},4,big_endian)+std::string(remainder,'x'))==std::u16string{65,0xdbff,0xdfff,0xfffd,0xfffd,0xfffd,0xfffd},"UTF-32 invalid scalars and each partial final unit use replacement");
        for(std::uint32_t first=0;first<=0x10ffff;first+=32768) {
            std::u16string expected=u"A";std::string bytes16=bom16+packed({65},2,big_endian),bytes32=bom32+packed({65},4,big_endian);
            auto append=[&](std::string& bytes,std::uint32_t value,unsigned width){for(unsigned n=0;n<width;++n)bytes.push_back(static_cast<char>(value>>((big_endian ? width-1-n : n)*8)));};
            for(auto value=first;value<std::min(first+32768,0x110000U);++value) {
                if(value>=0xd800 && value<=0xdfff)continue;
                append(bytes32,value,4);
                if(value<=0xffff){expected.push_back(static_cast<char16_t>(value));append(bytes16,value,2);}
                else {const auto high=0xd800+((value-0x10000)>>10),low=0xdc00+((value-0x10000)&0x3ff);expected.push_back(static_cast<char16_t>(high));expected.push_back(static_cast<char16_t>(low));append(bytes16,high,2);append(bytes16,low,2);}
            }
            require(decode(bytes16)==expected && decode(bytes32)==expected,"Exhaustive Unicode scalar corpus across UTF-16/32 byte orders");
            require(abc::encode_text_bytes(expected,{big_endian ? abc::TextEncodingKind::utf16_be : abc::TextEncodingKind::utf16_le,false,true},{})==bytes16.substr(bom16.size())
                && abc::encode_text_bytes(expected,{big_endian ? abc::TextEncodingKind::utf32_be : abc::TextEncodingKind::utf32_le,false,true},{})==bytes32.substr(bom32.size()),"Exhaustive Unicode encoder corpus across both byte orders");
            const auto utf8=abc::encode_text_bytes(expected,{abc::TextEncodingKind::utf8,false,true},{});require(utf8==abc::to_utf8(expected,true) && abc::decode_text_bytes(utf8,{abc::TextEncodingKind::utf8,false,true},false,{})==expected,"Exhaustive Unicode UTF-8 encoding and decoding against the existing converter");
        }
    }
    require(decode(std::string_view{"\xff\xfe\0\0\x41\0",6})==u"\ufffd","UTF-16LE BOM followed by a NUL is detected as the longer UTF-32LE BOM, matching StreamReader");
    error([&]{(void)decode(std::string(1'048'577,'a'));},"E_LIMIT");
    error([&]{(void)decode(std::string_view{"\xff",1});},"E_ENCODING");
}

void native_short_routine_bodies_language() {
    result("function Twice(n:integer):integer:=n*2;procedure Say(n:integer):=Writeln(Twice(n));begin Say(3);end.","6\n");
    result("function Choose(n:integer):integer:=if n>0 then n else -n;begin Writeln(Choose(-3));end.","3\n");
    result("function Fact(n:integer):integer:=if n=0 then 1 else n*Fact(n-1);begin Writeln(Fact(5));end.","120\n");
    result("procedure Bump(var n:integer):=Inc(n);function Total(params n:array of integer):integer:=n.Sum;begin var n:=3;Bump(n);Writeln(n,' ',Total(1,2,3));end.","4 6\n");
    result("procedure Skip:=exit;procedure Say(n:integer:=2):=if n>0 then Writeln(n);begin Skip;Say;end.","2\n");
    result("procedure Several:=begin Write('A');Write('B');end;begin Several;end.","AB");
    result("type C=class n:integer:=2;constructor(value:integer):=n:=n+value;function Get:integer:=n;procedure Add(value:integer):=n:=n+value;end;begin var c:=new C(3);c.Add(4);Writeln(c.Get);end.","9\n");
    result("type C=class n:integer:=2;constructor:=Inc(n);end;begin Writeln(new C.n);end.","3\n");
    result("type C=class n:integer;constructor Create(value:integer):=n:=value;end;begin Writeln(new C(7).n);end.","7\n");
    result("type C=class n:integer:=1;constructor(value:integer);function Get:integer;procedure Add(value:integer:=2);end;constructor C.Create(value:integer):=n:=n+value;function C.Get:=n;procedure C.Add:=n:=n+value;begin var c:=new C(3);c.Add;Writeln(c.Get);end.","6\n");
    result("type C=class n:integer;function Get:integer:=n;procedure SetN(value:integer):=n:=value;property Value:integer read Get write SetN;end;begin var c:=new C;c.Value:=7;Writeln(c.Value);end.","7\n");
    result("type C=class n:integer;function Mapper:integer->integer:=x->x+n;end;begin var c:=new C;c.n:=3;var f:=c.Mapper;c:=nil;Writeln(f(4));end.","7\n");
    result("type C=class n:integer:=3;constructor:=exit;end;begin Writeln(new C.n);end.","3\n");
    compile_error("function F:integer:='abc';begin Writeln('NEVER');end.","E_TYPE");
    compile_error("type C=class procedure SetN(n:integer):=n:='abc';end;begin end.","E_TYPE");
    compile_error("type C=class constructor:=exit(1);end;begin end.","E_TYPE");
    compile_error("type C=class constructor:=Self:=new C;end;begin end.","E_TYPE");
    compile_error("procedure Bad:=1+2;begin end.","E_TYPE");
    compile_error("type C=class function F:integer;abstract:=1;end;begin end.","E_TYPE");
    compile_error("type C=class procedure P;abstract:=Writeln(1);end;begin end.","E_TYPE");
    compile_error("type C=class function F:integer;virtual:='wrong';end;begin end.","E_TYPE");
    compile_error("function F:integer;virtual:=1;begin end.","E_TYPE");
    compile_error("type C=class function F:integer;virtual;:=1;end;begin end.","E_SYNTAX");
    runtime_error("function Bad(n:integer):integer:=1 div n;begin Writeln(Bad(0));end.","E_DIV_ZERO");
    runtime_error("type C=class function Get:integer:=7;end;begin var c:C;Writeln(c.Get);end.","E_NIL");
}

void native_class_field_initializers_language() {
    result("type C=class n:integer:=7;s:string:='abc';end;begin var c:=new C;Writeln(c.n,' ',c.s);end.","7 abc\n");
    result("type C=class n:integer:=2;a:array of integer:=Arr(1,2);end;begin var c:=new C;var d:=new C;c.a[0]:=7;Writeln(c.a,' ',d.a,' ',c=d);end.","[7,2] [1,2] False\n");
    result("type C=class n:integer:=2;constructor(value:integer);begin n:=n+value;end;end;begin Writeln(new C(3).n);end.","5\n");
    result("type C=class n:integer:=2;constructor(value:integer);end;constructor C.Create(value:integer);begin n:=n+value;end;begin Writeln(new C(4).n);end.","6\n");
    result("type C=class n:integer:=3;m:integer:=n+1;constructor(n:integer);begin m:=m+n;end;end;begin var c:=new C(10);Writeln(c.n,' ',c.m);end.","3 14\n");
    result("type C=class n:integer:=Later();function Later:integer;begin Result:=3;end;end;begin Writeln(new C.n);end.","3\n");
    result("type C=class n:integer:=Later();function Later:integer;end;function C.Later:integer;begin Result:=3;end;begin Writeln(new C.n);end.","3\n");
    result("type C=class n:integer:=2;f:integer->integer:=x->x+n;end;begin var c:=new C;var f:=c.f;c.n:=7;c:=nil;Writeln(f(3));end.","10\n");
    result("type C=class same:C:=Self;end;begin var c:=new C;Writeln(c.same=c);end.","True\n");
    result("function Next:integer;begin Write('I');Result:=3;end;type C=class n:integer:=Next();constructor(value:integer);begin Write('B');end;end;function Arg:integer;begin Write('A');Result:=1;end;begin var c:=new C(Arg());Writeln(' ',c.n);end.","AIB 3\n");
    result("var count:integer;function Next:integer;begin Inc(count);Result:=count;end;type C=class a:integer:=Next();b:integer:=Next();end;begin var c:=new C;var d:=new C;Writeln(c.a,' ',c.b,' ',d.a,' ',d.b);end.","1 2 3 4\n");
    result("var count:integer;function Next:integer;begin Inc(count);Result:=count;end;type C=class n:integer:=Next();end;begin var c:C;var a:=new C[2];Writeln(c=nil,' ',a[0]=nil,' ',default(C)=nil,' ',count);end.","True True True 0\n");
    result("type C=class n:integer:=3;constructor;begin Exit;n:=9;end;end;begin Writeln(new C.n);end.","3\n");
    result("var g:integer:=7;type C=class n:integer:=g;constructor(g:integer);begin end;end;begin Writeln(new C(10).n);end.","7\n");
    result("type C=class n:integer:=2;constructor;var before:integer:=n+1;begin Writeln(before);end;end;begin var c:=new C;end.","3\n");
    result("type C=class n:integer:=2;f:integer->integer:=x->x+n;s:string:=nil;end;begin var c:=new C;Writeln(c.f(3),' ',c.s=nil);end.","5 True\n");
    result("type N=class n:integer:=1;end;C=class a:N:=new N;end;begin var c:=new C;Writeln(c.a.n);end.","1\n");
    compile_error("type C=class n:integer:='abc';end;begin Writeln('NEVER');end.","E_TYPE");
    compile_error("type C=class n,m:integer:=1;end;begin end.","E_TYPE");
    compile_error("type C=class n:integer:=missing;end;begin end.","E_NAME");
    compile_error("type C=class n:integer:=value;constructor(value:integer);begin end;end;begin end.","E_NAME");
    result("type R=record n:integer:=1;end;begin var r:R;Writeln(r.n);end.","1\n");
    runtime_error("function Bad:integer;begin Assert(False);Result:=1;end;type C=class n:integer:=Bad();constructor;begin Write('NEVER');end;end;begin var c:=new C;end.","E_ASSERT");
    abc::ExecutionOptions options;options.call_limit=4;error([&]{(void)run("type N=class next:N:=new N;end;begin var n:=new N;end.","",options);},"E_LIMIT");
    auto p=abc::compile("type C=class n:integer:=3;end;begin var c:=new C;end.");require(std::count_if(p.routines.begin(),p.routines.end(),[](const auto& r){return r.constructor;})==1,"Field initializers synthesize a verified constructor when none is declared");
    require(std::count_if(p.routines.begin(),p.routines.end(),[](const auto& r){return r.name=="c.$initialize_fields" && r.owner!=abc::Type::invalid && r.result==abc::Type::unit;})==1,"Field initializer has its own exact Self scope rather than constructor parameters");
    for(auto& op:p.code)if(op.op==abc::Op::construct_user){op.op=abc::Op::make_default;op.operand=1;}error([&]{abc::verify(p);},"E_BYTECODE");
}

void native_external_class_methods_language() {
    result("type C=class private n:integer;public constructor Create(value:integer);function Get:integer;procedure Add(value:integer:=2);end;constructor C.Create(value:integer);begin n:=value;end;function C.Get:integer;begin Result:=n;end;procedure C.Add(value:integer);begin n:=n+value;end;begin var c:=new C(3);c.Add;Writeln(c.Get,' ',c.n);end.","5 5\n");
    result("type C=class n:integer;constructor(value:integer);function Get(offset:integer):integer;end;constructor C.Create;begin n:=value;end;function C.Get;begin Result:=n+offset;end;begin Writeln(new C(4).Get(3));end.","7\n");
    result("type C=class function F(n:integer):integer;function G(n:integer):integer;end;function C.G(n:integer):integer;begin if n=0 then Result:=0 else Result:=F(n-1)+1;end;function C.F(n:integer):integer;begin Result:=G(n)+1;end;begin Writeln(new C.F(3));end.","7\n");
    result("type N=integer;C=class function F(n:N):N;end;function C.F(n:integer):integer;begin Result:=n+1;end;begin Writeln(new C.F(2));end.","3\n");
    result("type C=class n:integer;procedure Change(var value:integer);procedure SetN(const value:integer);function Total(params values:array of integer):integer;end;procedure C.Change(var value:integer);begin Inc(value);n:=value;end;procedure C.SetN(const value:integer);begin n:=value;end;function C.Total(params values:array of integer):integer;begin Result:=n+values.Sum;end;begin var c:=new C;var n:=3;c.Change(n);c.SetN(n);Writeln(n,' ',c.Total(1,2),' ',c.Total());end.","4 7 4\n");
    result("type C=class private n:integer;function Get:integer;procedure SetN(value:integer);public property Value:integer read Get write SetN;end;procedure C.SetN(value:integer);begin n:=value*2;end;function C.Get:integer;begin Result:=n;end;begin var c:=new C;c.Value:=3;Writeln(c.Value,' ',c.Get);end.","6 6\n");
    result("type C=class private n:integer;public function Mapper:integer->integer;end;function C.Mapper;begin Result:=x->x+n;end;begin var c:=new C;c.n:=5;var f:=c.Mapper;c:=nil;Writeln(f(2));end.","7\n");
    result("type C=class private a:integer;protected b:integer;internal c:integer;public d:integer;function Total:integer;end;function C.Total;begin Result:=a+b+c+d;end;procedure Change(c:C);begin c.a:=1;c.b:=2;c.c:=3;c.d:=4;end;begin var c:=new C;Change(c);Writeln(c.Total);end.","10\n");
    result("type C=class private function F(n:integer:=2):integer;public function G:integer;begin Result:=F;end;end;function C.F(n:integer):integer;begin Result:=n+1;end;begin Writeln(new C.G);end.","3\n");
    result("type C=class function F:integer;end;D=class function F:integer;end;function D.F:integer;begin Result:=4;end;function C.F:integer;begin Result:=3;end;begin Writeln(new C.F,' ',new D.F);end.","3 4\n");
    result("type C=class private function F:integer;end;function c.f:integer;begin Result:=7;end;begin Writeln(new C.F);end.","7\n");
    runtime_error("type C=class function F:integer;end;function C.F:integer;begin Result:=7;end;begin var c:C;Writeln(c.F);end.","E_NIL");
    for(const auto source:{
        "type C=class function F:integer;end;begin end.",
        "type C=class end;procedure C.F;begin end;begin end.",
        "procedure Missing.F;begin end;begin end.",
        "type R=record n:integer;end;procedure R.F;begin end;begin end."
    })compile_error(source,"E_NAME");
    for(const auto source:{
        "type C=class function F:integer;begin Result:=1;end;end;function C.F:integer;begin Result:=2;end;begin end.",
        "type C=class procedure F;end;procedure C.F;begin end;procedure C.F;begin end;begin end."
    })compile_error(source,"E_DUPLICATE");
    for(const auto source:{
        "type C=class function F:integer;end;function C.F:real;begin Result:=1;end;begin end.",
        "type C=class function F:integer;end;procedure C.F;begin end;begin end.",
        "type C=class procedure F;end;function C.F:integer;begin Result:=1;end;begin end.",
        "type C=class procedure F(n:integer);end;procedure C.F(n:real);begin end;begin end.",
        "type C=class procedure F(n:integer);end;procedure C.F(value:integer);begin end;begin end.",
        "type C=class procedure F(var n:integer);end;procedure C.F(n:integer);begin end;begin end.",
        "type C=class procedure F(const n:integer);end;procedure C.F(n:integer);begin end;begin end.",
        "type C=class procedure F(params n:array of integer);end;procedure C.F(n:array of integer);begin end;begin end.",
        "type C=class procedure F(n:integer);end;procedure C.F();begin end;begin end.",
        "type C=class procedure F(n:integer);end;procedure C.F(n,m:integer);begin end;begin end.",
        "type C=class procedure F(n:integer:=1);end;procedure C.F(n:integer:=1);begin end;begin end.",
        "type C=class constructor;end;procedure C.Create;begin end;begin end.",
        "type C=class procedure Create;end;constructor C.Create;begin end;begin end.",
        "constructor Create;begin end;begin end."
    })compile_error(source,"E_TYPE");
    compile_error("type C=class procedure C.F;begin end;end;begin end.","E_TYPE");
    auto p=abc::compile("type C=class a:integer;private b:integer;protected c:integer;internal d:integer;public e:integer;procedure F;end;procedure C.F;begin a:=7;end;begin var c:=new C;c.F;end.");
    const auto& fields=p.types.front().fields;require(fields[0].access==abc::MemberAccess::private_member && fields[1].access==abc::MemberAccess::private_member && fields[2].access==abc::MemberAccess::protected_member && fields[3].access==abc::MemberAccess::internal_member && fields[4].access==abc::MemberAccess::public_member,"Class fields retain declared visibility and default private access; all are accessible in this module");
    const auto method=std::find_if(p.routines.begin(),p.routines.end(),[](const auto& r){return r.name=="c.f";});require(method!=p.routines.end() && method->access==abc::MemberAccess::public_member,"External bodies retain declaration visibility");
    for(int kind=0;kind<4;++kind){auto bad=p;if(kind==0)bad.types.front().fields.front().access=static_cast<abc::MemberAccess>(99);if(kind==1)bad.routines.front().access=static_cast<abc::MemberAccess>(99);if(kind==2)bad.locals.front().access=abc::MemberAccess::private_member;if(kind==3){bad.routines.front().access=abc::MemberAccess::private_member;bad.routines.front().owner=abc::Type::invalid;}error([&]{abc::verify(bad);},"E_BYTECODE");}
    try{(void)run("type C=class procedure F;end;begin\nWriteln('NEVER');\nend.");require(false,"Expected missing implementation");}catch(const abc::Error& e){require(e.code=="E_NAME" && e.russian=="Для объявленного метода класса нет реализации","Missing external body diagnosed before execution in Russian and English");}
}

void native_class_constructors_language() {
    result("type C=class n:integer;constructor Create(value:integer);begin n:=value;end;end;begin var c:=new C(7);Writeln(c.n);end.","7\n");
    result("type C=class n:integer;constructor(value:integer:=3);begin n:=value;end;end;begin Writeln(new C().n,' ',new C.n,' ',new C(7).n);end.","3 3 7\n");
    result("type C=class n:integer;constructor;begin n:=5;end;end;begin var c:=new C;Writeln(c.n);var a:=new C[2];Writeln(a[0]=nil,' ',default(C)=nil);end.","5\nTrue True\n");
    result("type C=class n:integer;property Value:integer read n write n;constructor(value:integer);begin Self.Value:=value;end;function Get:integer;begin Result:=Value;end;end;begin Writeln(new C(7).Get());end.","7\n");
    result("type C=class n:integer;constructor(var value:integer);begin Inc(value);n:=value;end;end;begin var n:=4;var c:=new C(n);Writeln(c.n,' ',n);end.","5 5\n");
    result("type C=class n:integer;constructor(params values:array of integer);begin n:=values.Sum;end;end;begin Writeln(new C().n,' ',new C(1,2,3).n,' ',new C(Arr(4,5)).n);end.","0 6 9\n");
    result("type C=class n:integer;constructor(value:integer);begin n:=value;if value=1 then Exit;n:=value*2;end;end;begin Writeln(new C(1).n,' ',new C(2).n);end.","1 4\n");
    result("type N=class next:N;n:integer;constructor(value:integer);begin n:=value;if value>0 then next:=new N(value-1);end;end;begin var n:=new N(2);Writeln(n.n,' ',n.next.n,' ',n.next.next.n,' ',n.next.next.next=nil);end.","2 1 0 True\n");
    result("type C=class f:integer->integer;n:integer;constructor(value:integer);begin n:=value;f:=x->x+n;end;end;begin var c:=new C(3);Writeln(c.f(4));end.","7\n");
    result("type C=class s:string;a:array of integer;constructor;begin Writeln(s=nil,' ',a=nil);end;end;begin var c:=new C;end.","True True\n");
    result("type C=class n:integer;constructor(a,b:integer);begin Write('C');n:=a+b;end;end;function A:integer;begin Write('A');Result:=2;end;function B:integer;begin Write('B');Result:=3;end;begin var c:=new C(A(),B());Writeln(' ',c.n);end.","ABC 5\n");
    {
        const auto p=abc::compile("type C=class n:integer;constructor(value:integer);begin Write('BODY');n:=value;end;end;function Arg:integer;begin Write('ARG');Result:=7;end;begin var c:=new C(Arg());end.");std::istringstream in;std::ostringstream out;abc::ExecutionOptions limits;limits.allocation_limit=3;
        error([&]{abc::execute(p,in,out,limits);},"E_LIMIT");require(out.str()=="ARG","Constructor argument side effects precede object allocation and allocation failure precedes its body");
    }
    runtime_error("type C=class constructor(n:integer);begin Assert(False);end;end;begin var c:=new C(1);end.","E_ASSERT");
    runtime_error("type N=class next:N;constructor;begin next:=Self;Assert(False);end;end;begin var n:=new N;end.","E_ASSERT");
    for(const auto source:{"type C=class constructor(n:integer);begin end;end;begin var c:=new C('abc');end.","type C=class constructor Build;begin end;end;begin end.","type C=class constructor;begin Exit(1);end;end;begin end."})compile_error(source,"E_TYPE");
    result("type C=class value:integer:=3;constructor(n:integer);begin value:=n;end;end;begin var c:=new C;Writeln(c.value);end.","3\n");
    compile_error("type C=class constructor;begin end;constructor;begin end;end;begin end.","E_DUPLICATE");
    compile_error("type C=class constructor;begin end;end;begin var c:=new C;c.Create();end.","E_UNSUPPORTED");
    abc::ExecutionOptions options;options.call_limit=2;error([&]{(void)run("type N=class next:N;constructor;begin next:=new N;end;end;begin var n:=new N;end.","",options);},"E_LIMIT");
    auto p=abc::compile("type C=class n:integer;constructor(value:integer);begin n:=value;end;end;begin var c:=new C(7);end.");const auto ctor=std::find_if(p.routines.begin(),p.routines.end(),[](const auto& r){return r.constructor;});require(ctor!=p.routines.end() && ctor->result==abc::Type::unit && ctor->owner==ctor->parameters[0].type,"Constructor body has a closed receiver and unit signature, with a dedicated object-producing call");
    for(int kind=0;kind<4;++kind){auto bad=p;for(auto& op:bad.code)if(op.op==abc::Op::construct_user){if(kind==0)op.type=abc::Type::integer;if(kind==1)op.operand=bad.routines.size();if(kind==2){op.op=abc::Op::call_user;op.type=abc::Type::unit;}if(kind==3){op.op=abc::Op::make_default;op.operand=1;}}error([&]{abc::verify(bad);},"E_BYTECODE");}
    const auto id=static_cast<std::size_t>(ctor-p.routines.begin());for(int kind=0;kind<2;++kind){auto bad=p;if(kind==0)bad.routines[id].constructor=false;else bad.routines[id].owner=abc::Type::invalid;error([&]{abc::verify(bad);},"E_BYTECODE");}
    p=abc::compile("type C=class constructor(n:integer);begin end;end;P=procedure(c:C;n:integer);procedure F(c:C;n:integer);begin end;begin var f:P:=F;end.");const auto ci=std::find_if(p.routines.begin(),p.routines.end(),[](const auto& r){return r.constructor;})-p.routines.begin();for(auto& op:p.code)if(op.op==abc::Op::routine_value)op.operand=static_cast<std::size_t>(ci);error([&]{abc::verify(p);},"E_BYTECODE");
}

void native_class_properties_language() {
    result("type C=class n:integer;property Value:integer read n write n;end;begin var c:=new C;c.Value:=7;Writeln(c.Value,' ',c.n);end.","7 7\n");
    result("type C=class n,calls:integer;property Value:integer read Get write SetN;function Get:integer;begin Inc(calls);Result:=n;end;procedure SetN(value:integer);begin n:=value*2;end;end;begin var c:=new C;c.Value:=3;Writeln(c.Value,' ',c.Value,' ',c.calls);end.","6 6 2\n");
    result("type C=class n:integer;property ReadOnly:integer read n;property WriteOnly:integer write n;procedure Change;begin WriteOnly:=ReadOnly+1;end;end;begin var c:=new C;c.WriteOnly:=7;c.Change;Writeln(c.ReadOnly);end.","8\n");
    result("type C=class a:array of integer;property Values:array of integer read a;end;begin var c:=new C;c.a:=Arr(1,2);c.Values[0]:=7;Writeln(c.a);end.","[7,2]\n");
    result("type D=class n:integer;end;C=class child:D;property Value:D read child;end;begin var c:=new C;c.child:=new D;c.Value.n:=7;Writeln(c.child.n);end.","7\n");
    result("type F=integer->integer;C=class f:F;property Callback:F read f write f;end;begin var c:=new C;c.Callback:=x->x+1;Writeln(c.Callback(2));end.","3\n");
    result("type R=record n:integer;a:array of integer;end;C=class r:R;property Value:R read r write r;end;var c:C;procedure Change(var n:integer);begin var r:R;r.n:=9;r.a:=Arr(2);c.Value:=r;Writeln(n);end;begin c:=new C;Change(c.r.n);var r:=c.Value;r.n:=4;r.a[0]:=7;Writeln(c.r.n,' ',r.n,' ',c.r.a[0]);end.","9\n9 4 7\n");
    result("type C=class n:integer;property P:integer read n write n;procedure Bump;begin P:=P+1;end;function Getter:()->integer;begin Result:=()->P;end;end;begin var c:=new C;c.Bump();var f:=c.Getter();c.P:=7;c:=nil;Writeln(f());end.","7\n");
    result("type C=class n:integer;property P:integer read n write n;end;var c,d:C;function Replace:integer;begin c:=d;Result:=7;end;begin c:=new C;d:=new C;var original:=c;c.P:=Replace();Writeln(original.n,' ',c.n);end.","7 0\n");
    for(const auto source:{"type C=class n:integer;property P:integer read n;end;begin var c:C;Writeln(c.P);end.","type C=class n:integer;property P:integer write n;end;begin var c:C;c.P:=1;end."})runtime_error(source,"E_NIL");
    {
        const auto p=abc::compile("type C=class n:integer;property P:integer write n;end;function V:integer;begin Write('V');Result:=7;end;begin var c:C;c.P:=V();end.");std::istringstream in;std::ostringstream out;error([&]{abc::execute(p,in,out);},"E_NIL");require(out.str()=="V","Property setter evaluates value before nil receiver and does not invoke a missing getter");
    }
    for(const auto source:{"type C=class n:integer;property P:integer read n;end;begin var c:=new C;c.P:=1;end.","type C=class n:integer;property P:integer write n;end;begin var c:=new C;Writeln(c.P);end.","type C=class n:integer;property P:integer read n write n;end;procedure F(var n:integer);begin end;begin var c:=new C;F(c.P);end.","type C=class n:byte;property P:integer read n;end;begin end.","type C=class function Get(n:integer):integer;begin Result:=n;end;property P:integer read Get;end;begin end.","type C=class procedure SetN(var n:integer);begin end;property P:integer write SetN;end;begin end.","type C=class function SetN(n:integer):integer;begin Result:=n;end;property P:integer write SetN;end;begin end.","type C=class property P:integer;end;begin end.","type C=class n:integer;property P:integer read n write n;end;begin var c:=new C;c.P:='abc';end.","type C=class n:integer;property P:integer read n;end;begin var c:=new C;c.P();end."})compile_error(source,"E_TYPE");
    compile_error("type C=class property P:integer read Missing;end;begin end.","E_NAME");
    for(const auto source:{"type C=class n:integer;property n:integer read n;end;begin end.","type C=class n:integer;property P:integer read n;property P:integer write n;end;begin end.","type C=class function P:integer;begin Result:=1;end;property P:integer read P;end;begin end."})compile_error(source,"E_DUPLICATE");
    compile_error("type C=class n:integer;property P:integer read n read n;end;begin end.","E_SYNTAX");
    abc::ExecutionOptions options;options.call_limit=2;error([&]{(void)run("type C=class property P:integer read Get;function Get:integer;begin Result:=P;end;end;begin var c:=new C;Writeln(c.P);end.","",options);},"E_LIMIT");
    const auto p=abc::compile("type C=class n:integer;property P:integer read n write n;end;begin var c:=new C;c.P:=7;Writeln(c.P);end.");
    require(std::count_if(p.routines.begin(),p.routines.end(),[](const auto& r){return r.name.starts_with("$property_");})==2,"Field properties lower to typed native getter/setter routines before execution");
    for(int kind=0;kind<2;++kind){auto bad=p;for(auto& r:bad.routines)if(r.name.starts_with("$property_set_")){if(kind==0)r.owner=abc::Type::integer;else r.parameters[1].type=abc::Type::real;}error([&]{abc::verify(bad);},"E_BYTECODE");}
    try{(void)run("type C=class n:integer;property P:integer read n;end;begin\nvar c:=new C;c.P:=1;\nend.");require(false,"Expected read-only property error");}catch(const abc::Error& e){require(e.code=="E_TYPE" && std::string_view(e.what())=="Property is read-only" && e.russian=="Свойство доступно только для чтения" && e.location.line==2,"Read-only property diagnostics retain English/Russian text and source location");}
}

void native_class_methods_language() {
    result("type C=class n:integer;procedure Add(value:integer);begin n:=n+value;end;function Get:integer;begin Result:=n;end;end;begin var c:=new C;c.Add(3);c.Add(4);Writeln(c.Get(),' ',c.Get);end.","7 7\n");
    result("var n:integer:=100;type C=class n:integer;procedure SetN(n:integer);begin Self.n:=n;end;function Get:integer;begin Result:=n;end;end;begin var c:=new C;c.SetN(7);Writeln(c.Get,' ',n);end.","7 100\n");
    result("type C=class base:integer;function Factor(n:integer):integer;begin if n=0 then Result:=base else Result:=n*Factor(n-1);end;end;begin var c:=new C;c.base:=2;Writeln(c.Factor(4));end.","48\n");
    result("type C=class n:integer;procedure Add(value:integer:=2);begin n:=n+value;end;function Total(params values:array of integer):integer;begin Result:=n+values.Sum;end;procedure Twice;begin Add;Self.Add(3);end;end;begin var c:=new C;c.Twice;Writeln(c.Total(),' ',c.Total(1,2),' ',c.Total(Arr(3,4)));end.","5 8 12\n");
    result("type C=class n:integer;function First(value:integer):integer;begin Result:=Second(value)+n;end;function Second(value:integer):integer;begin Result:=value*2;end;end;begin var c:=new C;c.n:=3;Writeln(c.First(4));end.","11\n");
    result("type C=class n:integer;procedure Bump(var value:integer);begin Inc(value);n:=value;end;end;begin var c:=new C;var n:=4;c.Bump(n);Writeln(n,' ',c.n);end.","5 5\n");
    result("type C=class n:integer;function Mapper:integer->integer;begin Result:=x->x+n;end;function Values:array of integer;begin Result:=Seq(1,2).Select(x->x+n).ToArray;end;end;begin var c:=new C;c.n:=3;var f:=c.Mapper();Writeln(c.Values);c:=nil;Writeln(f(4));end.","[4,5]\n7\n");
    result("type C=class n:integer;function Get:integer;begin Result:=n;end;function Mapper:integer->integer;begin Result:=x->x+Get();end;end;begin var c:=new C;c.n:=5;Writeln(c.Mapper()(2));end.","7\n");
    result("type C=class n:integer;procedure SetN(n:integer);begin Self.n:=n;end;end;var c,d:C;function Replace:integer;begin c:=d;Result:=7;end;begin c:=new C;d:=new C;var original:=c;c.SetN(Replace());Writeln(original.n,' ',c.n);end.","7 0\n");
    result("type C=class function Get:integer;begin Result:=3;end;end;D=class function Get:integer;begin Result:=4;end;end;begin var c:=new C;var d:=new D;Writeln(c.Get,' ',d.Get);end.","3 4\n");
    result("type C=class n:integer;function Get:integer;begin Result:=n;end;procedure SetN(value:integer);begin var n:=value+1;Self.n:=n;end;end;begin var c:=new C;c.SetN(3);Writeln(c.Get);end.","4\n");
    for(const auto source:{"type C=class function Get:integer;begin Result:=7;end;end;begin var c:C;Writeln(c.Get());end.","type C=class procedure P(n:integer);begin end;end;begin var c:C;c.P(1);end."})runtime_error(source,"E_NIL");
    {
        const auto p=abc::compile("type C=class procedure M(a,b:integer);begin Write('M');end;end;function L:C;begin Write('L');Result:=nil;end;function A:integer;begin Write('A');Result:=1;end;function B:integer;begin Write('B');Result:=2;end;begin L().M(A(),B());end.");std::istringstream in;std::ostringstream out;error([&]{abc::execute(p,in,out);},"E_NIL");require(out.str()=="LAB","Method receiver and arguments evaluate once in order before nil receiver check");
    }
    runtime_error("type C=class procedure P(n:integer);begin end;end;function Bad:integer;begin Assert(False);Result:=1;end;begin var c:C;c.P(Bad());end.","E_ASSERT");
    for(const auto source:{"type C=class procedure P(n:integer);begin end;end;begin var c:=new C;c.P('abc');end.","type C=class procedure P(n:integer);begin end;end;begin var c:=new C;c.P();end.","type C=class procedure P;begin Self:=new C;end;end;begin end.","type C=class function F:integer;begin Result:='abc';end;end;begin Writeln('never');end."})compile_error(source,"E_TYPE");
    compile_error("type C=class n:integer;procedure n;begin end;end;begin end.","E_DUPLICATE");
    compile_error("type C=class procedure P;begin end;procedure P;begin end;end;begin end.","E_DUPLICATE");
    result("type C=class function F(n:integer):integer;begin Result:=n;end;end;begin var c:=new C;var f:integer->integer:=c.F;Writeln(f(4));end.","4\n");
    compile_error("type C=class function F(n:integer):integer;begin Result:=n;end;end;begin var c:=new C;var f:=c.F;end.","E_UNSUPPORTED");
    abc::ExecutionOptions options;options.call_limit=2;error([&]{(void)run("type C=class function F:integer;begin Result:=F();end;end;begin new C.F();end.","",options);},"E_LIMIT");
    auto p=abc::compile("type C=class procedure P;begin end;end;begin var c:=new C;c.P();end.");auto method=std::find_if(p.routines.begin(),p.routines.end(),[](const auto& r){return r.owner!=abc::Type::invalid;});require(method!=p.routines.end() && method->parameters.front().type==method->owner && !method->parameters.front().by_reference,"Method receiver is a known closed class type in routine metadata");
    const auto index=static_cast<std::size_t>(method-p.routines.begin());for(int kind=0;kind<4;++kind){auto bad=p;auto& r=bad.routines[index];if(kind==0)r.owner=abc::Type::integer;if(kind==1)r.parameters[0].by_reference=true;if(kind==2)r.parameters[0].type=abc::Type::integer;if(kind==3)r.owner=static_cast<abc::Type>(64+bad.types.size());error([&]{abc::verify(bad);},"E_BYTECODE");}
}

void native_class_fields_language() {
    result("type C=class Count,Capacity:integer;Copy:integer->integer;end;begin var c:=new C;c.Count:=3;c.Capacity:=4;c.Copy:=x->x+c.Count;Writeln(c.Count,' ',c.Capacity,' ',c.Copy(2));end.","3 4 5\n");
    result("type C=class n:integer;s:string;a:array of integer;end;begin var c:C;Writeln(c=nil);c:=new C;Writeln(c.n,' ',c.s=nil,' ',c.a=nil);var d:=c;d.n:=7;Writeln(c.n,' ',c=d,' ',c=new C);end.","True\n0 True True\n7 True False\n");
    result("type N=class next:N;value:integer;end;begin var n:=new N;n.next:=n;n.value:=3;Writeln(n.next=n,' ',n.next.value);var a:=Lst(n);var c:=Copy(a);c[0].value:=9;Writeln(a[0].value,' ',c[0]=n);end.","True 3\n9 True\n");
    result("type A=class b:B;end;B=class a:A;end;begin var a:=new A;var b:=new B;a.b:=b;b.a:=a;Writeln(a.b.a=a,' ',b.a.b=b);end.","True True\n");
    result("type R=record owner:C;s:string;end;C=class r:R;nodes:array of C;end;begin var c:=new C;Writeln(c.r.owner=nil,' ',c.r.s=nil,' ',c.nodes=nil);c.r.owner:=c;c.nodes:=Arr(c);Writeln(c.r.owner=c,' ',c.nodes[0]=c);end.","True True True\nTrue True\n");
    result("type R=record n:integer;end;C=class r:R;end;var obj:C;var calls:integer;function GetC:C;begin Inc(calls);Result:=obj;end;procedure SetN(var n:integer);begin n:=9;end;begin obj:=new C;GetC().r.n:=7;SetN(GetC().r.n);Writeln(obj.r.n,' ',calls);end.","9 2\n");
    result("type C=class public n:integer;end;procedure Change(const c:C);begin c.n:=8;end;procedure Reset(out c:C);begin Writeln(c=nil);c:=new C;end;begin var c:=new C;Change(c);Writeln(c.n);Reset(c);Writeln(c.n);end.","8\nFalse\n0\n");
    result("type C=class n:integer;end;begin var a:=Lst(new C,new C);foreach var x in a do begin x.n:=7;Write(x.n);end;Writeln;var r:=Copy(a);Writeln(r[0]=a[0]);end.","77\nTrue\n");
    result("type C=class n:integer;f:integer->integer;end;begin var c:=new C;c.n:=2;c.f:=x->x+c.n;Writeln(c.f(3));c:=new C;c.n:=8;Writeln(c.f=nil);end.","5\nTrue\n");
    result("type C=class n:integer;end;R=record c:C;end;begin var r:R;r.c:=new C;r.c.n:=1;var s:=r;s.c.n:=7;Writeln(r.c.n);var a:=new C[1];Writeln(a[0]=nil,' ',default(C)=nil);end.","7\nTrue True\n");
    result("type A=class n:integer;end;B=A;begin var b:=new B;b.n:=4;Writeln(b.n);end.","4\n");
    result("type C=class end;begin var a:=new C;var b:=new C;Writeln(a=a,' ',a=b,' ',a<>nil);var f:=()->a=b;Writeln(f());end.","True False True\nFalse\n");
    for(const auto source:{"type C=class n:integer;end;begin var c:C;Writeln(c.n);end.","type C=class n:integer;end;begin var c:C;c.n:=1;end.","type C=class n:integer;end;procedure P(var n:integer);begin end;begin var c:C;P(c.n);end."})runtime_error(source,"E_NIL");
    compile_error("type C=class;begin end.","E_UNSUPPORTED");
    result("type A=class n:integer;end;B=class(A)end;begin var b:=new B;var a:A:=b;a.n:=7;Writeln(b.n);end.","7\n");
    compile_error("type C=class property X[i:integer]:integer read n;end;begin end.","E_NAME");
    compile_error("type C=class n:integer;n:integer;end;begin end.","E_DUPLICATE");
    compile_error("type A=class end;B=class end;begin var a:=new A;var b:=new B;a:=b;end.","E_TYPE");
    compile_error("type C=class n:integer;end;begin var c:=new C(1);end.","E_TYPE");
    compile_error("type C=class n:integer;end;begin var c:=new C;c.n:='abc';end.","E_TYPE");
    compile_error("type C=class n:integer;end;begin var c:=new C;Writeln(c.m);end.","E_NAME");
    compile_error("type C=class n:integer;end;procedure P(const c:C);begin c:=new C;end;begin end.","E_TYPE");
    auto p=abc::compile("type N=class next:N;n:integer;end;begin var a:=new N;a.next:=a;a.n:=1;end.");const auto type=p.locals[0].type;
    require(abc::type_info(p,type).kind==abc::CompoundKind::object_class && abc::type_info(p,type).fields[0].type==type,"Recursive native class fields have closed static types before execution");
    std::weak_ptr<abc::Aggregate> weak;
    {
        abc::ReferenceObjects objects;abc::Values values{p,20};values.observe_object=[&](const auto& object){objects.observe(object);};
        auto node=std::get<std::shared_ptr<abc::Aggregate>>(values.zero(type,true));weak=node;values.write(node->items[0],node);node.reset();
        require(!weak.expired() && objects.entries.size()==1,"Tracker records constructed reference objects, including otherwise unreachable cycles");
    }
    require(weak.expired(),"Execution-scoped cleanup breaks self-referential class cycles");
    try{
        abc::ReferenceObjects objects;abc::Values values{p,20};values.observe_object=[&](const auto& object){objects.observe(object);};
        auto node=std::get<std::shared_ptr<abc::Aggregate>>(values.zero(type,true));weak=node;values.write(node->items[0],node);
        throw abc::runtime_error(abc::RuntimeError::assertion_failed,{});
    }catch(const abc::Error&){require(weak.expired(),"Reference object cleanup also releases cycles during exception unwinding");}
    abc::ExecutionOptions options;options.allocation_limit=20;error([&]{(void)run("type C=class end;begin for var i:=1 to 100 do begin var c:=new C;end;end.","",options);},"E_LIMIT");
    options={};options.instruction_limit=100;error([&]{(void)run("type N=class next:N;end;begin var n:=new N;n.next:=n;while True do n:=n.next;end.","",options);},"E_LIMIT");
    for(int kind=0;kind<6;++kind){auto bad=p;auto& c=bad.types[static_cast<unsigned>(type)-64];if(kind==0)c.fields[0].type=abc::Type::unit;if(kind==1)c.fields[0].global=true;if(kind==2)c.fields.push_back(c.fields[0]);if(kind==3)c.kind=abc::CompoundKind::record;if(kind==4)c.rank=2;if(kind==5)c.fields[0].type=static_cast<abc::Type>(64+bad.types.size());error([&]{abc::verify(bad);},"E_BYTECODE");}
    for(int kind=0;kind<2;++kind){auto bad=p;for(auto& op:bad.code)if(op.op==abc::Op::ref_field){if(kind==0)op.operand=99;else op.type=abc::Type::integer;}error([&]{abc::verify(bad);},"E_BYTECODE");}
    try{(void)run("type C=class n:integer;end;begin\nvar c:C;c.n:=1;\nend.");require(false,"Expected class nil field diagnostic");}catch(const abc::Error& e){require(e.code=="E_NIL" && !e.russian.empty() && e.location.line==2,"Native class nil field errors retain bilingual diagnostic and source location");}
}

void list_copy_to_library() {
    result("begin var l:=Lst(1,2,3);var a:=new integer[5];l.CopyTo(a);Writeln(a);l.CopyTo(a,2);Writeln(a);l.CopyTo(1,a,0,2);Writeln(a);Writeln(l,' ',l.Capacity);end.","[1,2,3,0,0]\n[1,2,1,2,3]\n[2,3,1,2,3]\n[1,2,3] 3\n");
    result("begin var l:=Lst&<integer>;var a:=new integer[0];l.CopyTo(a);l.CopyTo(a,0);l.CopyTo(0,a,0,0);Writeln(a);var n:=Lst(1);n.CopyTo(1,a,0,0);Writeln(a);end.","[]\n[]\n");
    result("type R=record n:integer;a:array of integer;end;var l:List<R>;var a:array of R;procedure P(var n:integer);begin l.CopyTo(a);Writeln(n);n:=9;end;begin var r:R;r.n:=1;r.a:=Arr(2);l:=Lst(r);a:=new R[1];P(a[0].n);a[0].a[0]:=7;Writeln(a[0].n,' ',l[0].n,' ',r.a[0]);end.","1\n9 1 7\n");
    result("begin var l:=Lst(1,2);var a:=new integer[2];foreach var x in l do begin l.CopyTo(a);Write(x);end;Writeln(' ',a);end.","12 [1,2]\n");
    result("type A=array of integer;begin var l:=LstStr(nil,'abc');var a:=new string[3];l.CopyTo(a,1);Writeln(a);var b:=Arr(1);var refs:=Lst(b,b);var outp:=new A[2];refs.CopyTo(outp);outp[1][0]:=7;Writeln(b,' ',outp[0]=b);end.","[,nil,abc]\n[7] True\n");
    for(int size=0;size<=5;++size)for(int index=0;index<=size;++index)for(int count=0;count<=size-index;++count)for(int offset=0;offset<=2;++offset) {
        std::ostringstream expected;expected<<'[';for(int i=0;i<offset+count+1;++i){if(i)expected<<',';expected<<(i>=offset && i<offset+count ? index+i-offset+1 : 0);}expected<<"]\n";
        result("begin var l:=Range(1,"+std::to_string(size)+").ToList;var a:=new integer["+std::to_string(offset+count+1)+"];l.CopyTo("+std::to_string(index)+",a,"+std::to_string(offset)+","+std::to_string(count)+");Writeln(a);end.",expected.str());
    }
    for(const auto source:{"begin Lst(1).CopyTo(nil);end.","begin Lst(1).CopyTo(nil,-1);end.","begin Lst(1).CopyTo(-1,nil,-1,-1);end.","begin var l:List<integer>:=nil;l.CopyTo(nil);end."})runtime_error(source,"E_NIL");
    const std::array<std::string_view,8> calls{"CopyTo(2,nil,-1,0)","CopyTo(-1,new integer[0],-1,-1)","CopyTo(-1,new integer[0],-1,0)","CopyTo(0,new integer[0],-1,0)","CopyTo(0,new integer[0],1,0)","CopyTo(new integer[0])","CopyTo(-2147483648,nil,0,0)","CopyTo(0,new integer[0],0,1)"};
    const std::array<std::string_view,8> messages{"List index and count do not specify a valid range","List count is outside the allowed range","List index is outside the allowed range","List copy destination index must be nonnegative","List copy range exceeds destination array","List copy range exceeds destination array","List index and count do not specify a valid range","List copy range exceeds destination array"};
    for(std::size_t i=0;i<calls.size();++i){try{(void)run("begin\nLst(1)."+std::string(calls[i])+";\nend.");require(false,"Expected List CopyTo bounds error");}catch(const abc::Error& e){require(e.code=="E_RANGE" && std::string_view(e.what())==messages[i] && !e.russian.empty() && e.location.line==2,"CopyTo retains source check priority, Int32 subtraction, bilingual errors and location");}}
    for(const auto source:{"begin Lst(1).CopyTo();end.","begin Lst(1).CopyTo(new integer[1],0,1);end.","begin Lst(1).CopyTo(new real[1]);end.","begin Lst(1).CopyTo(new integer[1,1]);end.","begin Lst(1).CopyTo(new integer[1],1.5);end."})compile_error(source,"E_TYPE");
    {
        const auto p=abc::compile("function L:List<integer>;begin Write('L');Result:=nil;end;function I:integer;begin Write('I');Result:=0;end;function A:array of integer;begin Write('A');Result:=nil;end;function D:integer;begin Write('D');Result:=0;end;function C:integer;begin Write('C');Result:=0;end;begin L().CopyTo(I(),A(),D(),C());end.");std::istringstream in;std::ostringstream out;error([&]{abc::execute(p,in,out);},"E_NIL");require(out.str()=="LIADC","CopyTo evaluates receiver and all arguments in declared order before nil receiver");
    }
    const auto p=abc::compile("begin Lst(1).CopyTo(new integer[1]);end.");const auto op=std::find_if(p.code.begin(),p.code.end(),[](const auto& x){return x.op==abc::Op::list_copy;});
    abc::Values values{p,1000};const auto source=values.array(op->type,100),target=values.array(static_cast<abc::Type>(op->operand>>2),100);source->items[0]->value=std::int32_t{7};const std::array<abc::Value,1> args{target};abc::ExecutionOptions options;options.instruction_limit=10;
    error([&]{abc::list_copy(values,source,abc::ListCopy::all,args,options);},"E_LIMIT");require(std::get<std::int32_t>(target->items[0]->value)==0 && source->version==0,"CopyTo precharges work before changing existing target cells");
    options={};options.cancelled=[] {return true;};error([&]{abc::list_copy(values,source,abc::ListCopy::all,args,options);},"E_CANCELLED");
    for(int kind=0;kind<4;++kind){auto bad=p;for(auto& v:bad.code)if(v.op==abc::Op::list_copy){if(kind==0)v.operand=std::numeric_limits<std::size_t>::max();if(kind==1)v.operand=(v.operand&~std::size_t{3})|3;if(kind==2)v.type=abc::Type::integer;if(kind==3)v.operand=0;}error([&]{abc::verify(bad);},"E_BYTECODE");}
}

void explicit_list_types_language() {
    result("begin var a:=Lst&<integer>();a.Add(7);Writeln(a,' ',a.Capacity);Writeln(Lst&<string>.Count,' ',PABCSystem.Lst&<byte>().Count);Lst&<byte>.Add(2);end.","[7] 4\n0 0\n");
    result("begin Writeln(Lst&<real>(1,2.5));Writeln(Lst&<byte>(1,2,3));Writeln(Lst&<string>('a','bc'));Writeln(Lst&<char>('abc'));end.","[1,2.5]\n[1,2,3]\n[a,bc]\n[a,b,c]\n");
    result("begin var a:=Arr(1,2);var l:=Lst&<integer>(a);l[0]:=9;Writeln(a,' ',l);var c:=Lst&<integer>(l);c[0]:=7;Writeln(l,' ',c);var nested:=Lst&<List<integer>>(l);Writeln(nested.Count,' ',nested[0]=l);end.","[1,2] [9,2]\n[9,2] [7,2]\n1 True\n");
    result("begin var a:=Arr(1,2);var l:=Lst&<array of integer>(a);Writeln(l.Count,' ',l[0]=a);Writeln(Lst&<integer>(a.AsEnumerable));end.","1 True\n[1,2]\n");
    result("type R=record n:integer;a:array of integer;end;begin var r:R;r.n:=1;r.a:=Arr(2);var l:=Lst&<R>(r);l[0].n:=9;l[0].a[0]:=7;Writeln(r.n,' ',r.a[0]);var e:=Lst&<R>;Writeln(e.Count);end.","1 7\n0\n");
    result("type F=integer->integer;begin var l:=Lst&<F>(x->x+1);Writeln(l[0](2));var empty:=Lst&<F>;empty.Add(x->x*2);Writeln(empty[0](3));end.","3\n6\n");
    result("type &array=integer;begin var l:=Lst&<&array>(1,2);Writeln(l,' ',1<2,' ',2>1);var s:string:=nil;var n:List<integer>:=nil;Writeln(Lst&<string>(s),' ',Lst&<List<integer>>(n));end.","[1,2] True True\n[nil] [nil]\n");
    result("function Lst:integer;begin Result:=5;end;begin Writeln(Lst,' ',PABCSystem.Lst&<integer>(1,2));end.","5 [1,2]\n");
    for(const auto source:{"begin var l:=Lst&<integer>(nil);end.","begin var s:string:=nil;var l:=Lst&<char>(s);end.","begin var n:List<integer>:=nil;var l:=Lst&<integer>(n);end.","begin var a:array of integer:=nil;var l:=Lst&<integer>(a);end."})runtime_error(source,"E_NIL");
    for(const auto source:{"begin var l:=Lst&<integer,string>();end.","begin var l:=Lst&<integer>('abc');end.","begin var l:=Lst&<integer>(Arr(1.5));end.","begin var l:=Lst&<real>(Arr(1,2));end."})compile_error(source,"E_TYPE");
    for(const auto source:{"begin var l:=Abs&<integer>(1);end.","begin var l:=LstInt&<integer>();end.","function Lst:integer;begin Result:=1;end;begin var l:=Lst&<integer>();end.","begin var PABCSystem:=1;var l:=PABCSystem.Lst&<integer>();end."})compile_error(source,"E_UNSUPPORTED");
    for(const auto source:{"begin var l:=Lst&<>();end.","begin var l:=Lst&<integer();end.","begin var l:=Lst&<integer>&<integer>();end.","begin var l:=1&<integer>();end."})compile_error(source,"E_SYNTAX");
    compile_error("begin var l:=Lst&<MissingType>();end.","E_UNSUPPORTED");
    std::string excessive="begin var l:=Lst&<";for(int i=0;i<65;++i)excessive+=(i ? ",integer" : "integer");excessive+=">();end.";compile_error(excessive,"E_SYNTAX");
    const auto p=abc::compile("begin var a:=Lst&<byte>();var b:=Lst&<array of integer>();end.");require(abc::type_info(p,p.locals[0].type).element==abc::Type::byte && abc::type_info(p,abc::type_info(p,p.locals[1].type).element).kind==abc::CompoundKind::array,"Explicit factory elements are closed, known byte/array types before execution");
    abc::ExecutionOptions options;options.allocation_limit=20;error([&]{(void)run("begin var l:=Lst&<integer>(0.Iterate(x->x+1));end.","",options);},"E_LIMIT");
}

void list_factories_library() {
    result("begin Writeln(Lst(1,2,3),' ',Lst(1,2,3).Capacity);Writeln(LstInt(),' ',LstStr());Writeln(LstInt(word(2),byte(3)));Writeln(LstStr('a','bc',nil));Writeln(PABCSystem.Lst(4,5));end.","[1,2,3] 3\n[] []\n[2,3]\n[a,bc,nil]\n[4,5]\n");
    result("begin var a:=Arr(1,2);var l:=Lst(a);l[0]:=9;Writeln(a,' ',l);var s:=SeqGen(3,i->i+1);Writeln(Lst(s),' ',Lst(s).Capacity);var nested:=Lst(l);Writeln(nested.Count,' ',nested[0]=l);Writeln(Lst(l.AsEnumerable));end.","[1,2] [9,2]\n[1,2,3] 4\n1 True\n[9,2]\n");
    result("begin Writeln(Lst('abc'),' ',Lst('abc').Count);Writeln(Lst('a'),' ',LstStr('a'));var s:string:=nil;var l:List<integer>:=nil;Writeln(Lst(s),' ',Lst(l));Writeln(LstStr(nil),' ',LstStr(nil).Count);end.","[abc] 1\n[a] [a]\n[nil] [nil]\n[nil] 1\n");
    result("begin var a:=Arr(1);var b:=Arr(2);var l:=Lst(a,b);l[0][0]:=7;Writeln(a,' ',l);var jagged:=Arr(a,b);var c:=Lst(jagged);Writeln(c.Count,' ',c[0]=a);end.","[7] [[7],[2]]\n2 True\n");
    result("type R=record n:integer;a:array of integer;end;begin var r:R;r.n:=1;r.a:=Arr(2);var l:=Lst(r);var c:=Lst(Arr(r));l[0].n:=9;c[0].a[0]:=7;Writeln(r.n,' ',r.a[0],' ',c[0].n);end.","1 7 1\n");
    result("begin Writeln(Lst(1,2.5));Writeln(Lst(nil,'abc',nil));var a:=Arr('a','bc');Writeln(LstStr(a),' ',LstInt(Arr(1,2)));end.","[1,2.5]\n[nil,abc,nil]\n[a,bc] [1,2]\n");
    result("var order:string;function V(n:integer):integer;begin order:=order+Chr(Ord('0')+n);Result:=n;end;begin Writeln(Lst(V(1),V(2),V(3)),' ',order);end.","[1,2,3] 123\n");
    result("function Lst(n:integer):integer;begin Result:=n+10;end;begin Writeln(Lst(1),' ',PABCSystem.Lst(1));end.","11 [1]\n");
    result("begin var f:integer->integer:=x->x+1;var l:=Lst(f);Writeln(l[0](2));var records:=Lst((1,'a'),(2,'b'));Writeln(records);end.","3\n[(1,a),(2,b)]\n");
    for(const auto source:{"begin var a:array of integer:=nil;var l:=Lst(a);end.","begin var s:sequence of integer:=nil;var l:=Lst(s);end.","begin var a:array of string:=nil;var l:=LstStr(a);end.","begin var a:array of integer:=nil;var l:=LstInt(a);end."})runtime_error(source,"E_NIL");
    runtime_error("begin var l:=Lst(1,2);foreach var x in l do l[0]:=7;end.","E_MODIFIED");
    for(const auto source:{"begin var l:=Lst();end.","begin var l:=Lst(nil);end.","begin var l:=LstInt(1.5);end.","begin var l:=LstStr(1);end.","begin var l:=LstInt(Seq(1,2));end.","begin var l:=LstInt(Arr(word(1),word(2)));end.","begin var l:=Lst(new integer[1,1]);end.","begin var l:=Lst(True,1);end."})compile_error(source,"E_TYPE");
    result("begin var l:=LstInt(Arr(1,2));foreach var x in l do begin l.Capacity:=10;Write(x);end;end.","12");
    auto p=abc::compile("begin var a:=Lst(1,2);var b:=LstStr();var c:=LstInt();var d:=Lst('abc');var e:=Lst(a);end.");
    require(abc::type_info(p,p.locals[0].type).element==abc::Type::integer && abc::type_info(p,p.locals[1].type).element==abc::Type::string
        && abc::type_info(p,p.locals[2].type).element==abc::Type::integer && abc::type_info(p,p.locals[3].type).element==abc::Type::string
        && abc::type_info(p,p.locals[4].type).element==p.locals[0].type,"Factory overloads have known scalar and nested List element types before execution");
    abc::ExecutionOptions options;options.allocation_limit=30;error([&]{(void)run("begin var l:=Lst(0.Iterate(x->x+1));end.","",options);},"E_LIMIT");
    options={};options.instruction_limit=100;error([&]{(void)run("begin var l:=Lst(0.Iterate(x->x+1));end.","",options);},"E_LIMIT");
}

void list_capacity_library() {
    result("uses School;begin Writeln(FirstPrimes(5).Capacity,' ',Digits(0).Capacity,' ',Digits(0bi).Capacity,' ',Digits(123).Capacity);end.","5 1 1 4\n");
    result("begin var l:=new List<integer>;Writeln(l.Count,' ',l.Capacity);for var i:=1 to 9 do begin l.Add(i);Write(l.Capacity,' ');end;Writeln;end.","0 0\n4 4 4 4 8 8 8 8 16 \n");
    result("begin var l:=new List<integer>(3);Writeln(l.Count,' ',l.Capacity);l.AddRange(Arr(1,2,3));Writeln(l.Capacity);l.Insert(1,9);Writeln(l,' ',l.Capacity);l.Clear;Writeln(l.Count,' ',l.Capacity);l.Capacity:=0;Writeln(l.Capacity);end.","0 3\n3\n[1,9,2,3] 6\n0 6\n0\n");
    result("begin var l:=new List<integer>(Arr(1,2,3));Writeln(l,' ',l.Capacity);var c:=new List<integer>(l);c[0]:=9;Writeln(l,' ',c,' ',c.Capacity);Writeln(new List<integer>(new integer[0]).Capacity);end.","[1,2,3] 3\n[1,2,3] [9,2,3] 3\n0\n");
    result("begin var l:=new List<integer>(SeqGen(5,i->i));Writeln(l,' ',l.Capacity);Writeln(new List<char>('abc'),' ',new List<char>('abc').Capacity);Writeln(new List<integer>(Arr(1,2,3).AsEnumerable).Capacity);Writeln(new List<integer>(Seq(1,2,3)).Capacity);end.","[0,1,2,3,4] 8\n[a,b,c] 4\n3\n3\n");
    result("begin var l:=new List<integer>;Writeln(l.EnsureCapacity(0),' ',l.EnsureCapacity(1),' ',l.Count);Writeln(l.EnsureCapacity(3),' ',l.EnsureCapacity(5));l.Capacity:=2;Writeln(l.Capacity,' ',l.EnsureCapacity(3));l.Capacity:=1;l.TrimExcess;Writeln(l.Capacity);l.Capacity:=4;l.TrimExcess;Writeln(l.Capacity);end.","0 4 0\n4 8\n2 4\n1\n0\n");
    result("begin var l:=new List<integer>(4);l.AddRange(Arr(1,2,3));l.TrimExcess;Writeln(l.Capacity);l.RemoveAt(0);l.TrimExcess;Writeln(l.Capacity,' ',l);l.RemoveRange(0,2);Writeln(l.Capacity);l.TrimExcess;Writeln(l.Capacity);end.","4\n2 [2,3]\n2\n0\n");
    result("begin var l:=Arr(1,2,3).ToList;foreach var x in l do begin l.Capacity:=10;l.EnsureCapacity(20);l.TrimExcess;Write(x);end;Writeln(' ',l.Capacity);end.","123 3\n");
    result("begin var l:=new List<integer>(9);l.AddRange(Arr(1,2,3));Writeln(Copy(l).Capacity,' ',l.GetRange(1,2).Capacity,' ',l.ConvertAll(x->x+1).Capacity,' ',l.ToList.Capacity);l.AddRange(Arr(4,5,6,7,8,9,10));Writeln(l.Capacity);var m:=Arr(1,2).ToList;m.InsertRange(0,m);Writeln(m.Capacity,' ',m);end.","3 2 3 3\n18\n4 [1,2,1,2]\n");
    result("type R=record n:integer;a:array of integer;end;begin var r:R;r.n:=1;r.a:=Arr(2);var l:=new List<R>(Arr(r));l.Capacity:=10;var c:=new List<R>(l);c[0].n:=9;c[0].a[0]:=7;Writeln(l[0].n,' ',r.a[0]);end.","1 7\n");
    result("type R=record n:integer;end;var l:List<R>;procedure P(var n:integer);begin l.Capacity:=20;l.TrimExcess;n:=7;end;begin var r:R;l:=new List<R>(Arr(r));P(l[0].n);Writeln(l[0].n,' ',l.Capacity);end.","0 1\n");
    result("begin var l:=new List<integer>(word(2));l.Add(7);Writeln(l.Capacity);var calls:=0;var c:=new List<integer>(SeqGen(3,i->begin Inc(calls);Result:=i;end));Writeln(c,' ',calls);end.","2\n[0,1,2] 3\n");
    result("begin var l:=Arr(1,2,3).ToList;var c:=l.ConvertAll(x->begin if x=1 then l.RemoveAt(2);Result:=x;end);Writeln(c,' ',c.Capacity);end.","[1,2] 3\n");
    result("begin var l:=new List<char>(#55356#57101);Writeln(l.Count,' ',Ord(l[0]),' ',Ord(l[1]));end.","2 55356 57101\n");
    for(const auto source:{"begin var l:=new List<integer>(-1);end.","begin var l:=new List<integer>;l.EnsureCapacity(-1);end.","begin var l:=new List<integer>;l.Capacity:=-1;end.","begin var l:=Arr(1,2).ToList;l.Capacity:=1;end."})runtime_error(source,"E_RANGE");
    for(const auto source:{"begin var l:=new List<integer>(nil);end.","begin var s:sequence of integer:=nil;var result:=new List<integer>(s);end.","begin var a:array of integer:=nil;var result:=new List<integer>(a);end.","begin var a:List<integer>:=nil;var result:=new List<integer>(a);end.","begin var s:string:=nil;var result:=new List<char>(s);end.","begin var l:List<integer>:=nil;Writeln(l.Capacity);end.","begin var l:List<integer>:=nil;l.Capacity:=-1;end.","begin var l:List<integer>:=nil;l.EnsureCapacity(-1);end.","begin var l:List<integer>:=nil;l.TrimExcess;end."})runtime_error(source,"E_NIL");
    for(const auto source:{"begin var l:=new List<integer>(True);end.","begin new List<integer>(1,2);end.","begin new List<integer>(Arr(1.5));end.","begin new List<string>('abc');end.","begin var l:=new List<integer>;l.Capacity();end.","begin var l:=new List<integer>;l.Capacity:='abc';end.","begin var l:=new List<integer>;l.EnsureCapacity(1.5);end.","begin var l:=new List<integer>;l.TrimExcess(1);end.","procedure P(var n:integer);begin end;begin var l:=new List<integer>;P(l.Capacity);end."})compile_error(source,"E_TYPE");
    for(const auto source:{"begin var result:=new List<integer>(2147483647);end.","begin var l:=new List<integer>;l.Capacity:=2147483647;end.","begin var l:=new List<integer>;l.EnsureCapacity(2147483647);end."})runtime_error(source,"E_LIMIT");
    {
        const auto p=abc::compile("function L:List<integer>;begin Write('L');Result:=nil;end;function C:integer;begin Write('C');Result:=-1;end;begin L().Capacity:=C();end.");std::istringstream in;std::ostringstream out;
        error([&]{abc::execute(p,in,out);},"E_NIL");require(out.str()=="LC","Capacity setter evaluates receiver and value before nil access");
    }
    try{(void)run("begin\nvar l:=Arr(1).ToList;l.Capacity:=0;\nend.");require(false,"Expected capacity below Count");}
    catch(const abc::Error& e){require(e.code=="E_RANGE" && std::string_view(e.what())=="List capacity cannot be less than Count" && e.russian=="Ёмкость списка не может быть меньше Count" && e.location.line==2,"Capacity error has exact English/Russian text and source location");}
    auto p=abc::compile("begin var l:=new List<integer>(3);var n:=l.Capacity;var m:=l.EnsureCapacity(5);l.TrimExcess;l.Capacity:=0;end.");
    require(abc::type_info(p,p.locals[0].type).kind==abc::CompoundKind::list && p.locals[1].type==abc::Type::integer && p.locals[2].type==abc::Type::integer,"Constructor and capacity results have static types");
    const auto type=p.locals[0].type;abc::Values values{p,1000};auto l=values.array(type,100);const auto cell=l->items[0];abc::ExecutionOptions options;options.instruction_limit=10;
    error([&]{(void)abc::list_capacity(values,type,l,abc::ListCapacity::set,200,options);},"E_LIMIT");require(l->list_capacity==100 && l->items[0]==cell,"Capacity work quota is checked before allocation and preserves cells");
    options={};options.cancelled=[] {return true;};error([&]{(void)abc::list_capacity(values,type,l,abc::ListCapacity::ensure,200,options);},"E_CANCELLED");require(l->list_capacity==100,"Cancelled capacity change leaves storage unchanged");
    options={};(void)abc::list_capacity(values,type,l,abc::ListCapacity::ensure,200,options);require(l->items[0]!=cell && l->items[0]->value==cell->value && l->items.size()==100 && l->version==0 && l->list_capacity==200,"Capacity growth replaces physical slots while preserving values, count and enumerator version");
    abc::Values limited{p,10};auto empty=limited.array(type,0);limited.set_list_capacity(empty,6);error([&]{limited.set_list_capacity(empty,5);},"E_LIMIT");require(empty->list_capacity==6,"Every replacement buffer is charged against cumulative List storage quota");
    options={};options.allocation_limit=10;error([&]{(void)run("begin var l:=new List<integer>(11);end.","",options);},"E_LIMIT");
    for(int kind=0;kind<4;++kind){auto bad=p;for(auto& op:bad.code)if(op.op==abc::Op::list_capacity){if(kind==0)op.operand=std::numeric_limits<std::size_t>::max();if(kind==1)op.type=abc::Type::integer;if(kind==2)op.operand=static_cast<std::size_t>(abc::ListCapacity::trim);if(kind==3)op.type=abc::Type::unit;}error([&]{abc::verify(bad);},"E_BYTECODE");}
}

void timing_library() {
    result("begin var start:=Milliseconds;Sleep(2);Writeln(Milliseconds-start>=2,' ',MillisecondsDelta>=0);Sleep(0);end.","True True\n");
    result("function Milliseconds:integer;begin Result:=7;end;begin Writeln(Milliseconds,' ',PABCSystem.Milliseconds>=0);PABCSystem.Sleep(0);Writeln(PABCSystem.MillisecondsDelta()>=0);end.","7 True\nTrue\n");
    result("begin Seq(1,2).ForEach(x->Sleep(0));var f:=()->Milliseconds;Writeln(f()>=0);end.","True\n");
    const auto p=abc::compile("begin var a:=Milliseconds;var b:=MillisecondsDelta();Sleep(0);end.");require(p.locals[0].type==abc::Type::integer && p.locals[1].type==abc::Type::integer,"Both timing counters have known integer types before execution");
    std::uint64_t now=0;std::vector<std::uint32_t> waits;
    abc::TimeContext time([&]{return now;},[&](std::uint32_t delay){waits.push_back(delay);now+=static_cast<std::uint64_t>(delay)*1'000'000;});
    now=5'400'000;require(time.milliseconds({})==5,"Milliseconds truncates elapsed fractional milliseconds");
    now=7'900'000;require(time.milliseconds({})==7,"Milliseconds reads do not reset elapsed origin");
    now=8'400'000;require(time.delta({})==8,"Milliseconds reads do not reset the independent delta origin");
    now=9'100'000;require(time.delta({})==0,"Delta truncates a sub-millisecond interval");
    now=10'100'000;require(time.milliseconds({})==10,"Total remains independent of delta calls");
    now=10'600'000;require(time.delta({})==1,"Delta uses the timestamp of its previous call including fractional remainder");
    abc::TimeContext other([&]{return now;},[&](std::uint32_t delay){now+=static_cast<std::uint64_t>(delay)*1'000'000;});
    now=11'000'000;require(other.milliseconds({})==0 && time.milliseconds({})==11,"Each execution context has its own time origin");
    now=0;abc::TimeContext sleeper([&]{return now;},[&](std::uint32_t delay){waits.push_back(delay);now+=static_cast<std::uint64_t>(delay)*1'000'000;});waits.clear();
    sleeper.sleep(25,{},{});require(waits==std::vector<std::uint32_t>{20,5} && sleeper.milliseconds({})==25,"Sleep divides long waits into cancellable bounded intervals");
    waits.clear();sleeper.sleep(0,{},{});require(waits==std::vector<std::uint32_t>{0},"Sleep zero yields without advancing fake time");
    require(sleeper.delta({})==25,"Sleep and total reads do not reset delta");
    now=0;abc::TimeContext wide([&]{return now;});now=static_cast<std::uint64_t>(INT32_MAX)*1'000'000+999'999;
    require(wide.milliseconds({})==INT32_MAX,"Largest integer millisecond value remains representable");
    now=(static_cast<std::uint64_t>(INT32_MAX)+1)*1'000'000;error([&]{(void)wide.milliseconds({});},"E_OVERFLOW");
    error([&]{(void)wide.delta({});},"E_OVERFLOW");require(wide.delta({})==0,"Delta stores its new timestamp before integer overflow is reported");
    abc::ExecutionOptions options;int pauses=0;now=0;
    abc::TimeContext cancellable([&]{return now;},[&](std::uint32_t delay){++pauses;now+=static_cast<std::uint64_t>(delay)*1'000'000;});
    options.cancelled=[&]{return pauses>=2;};error([&]{cancellable.sleep(-1,{},options);},"E_CANCELLED");require(pauses==2 && now==40'000'000,"Infinite Sleep cooperatively observes cancellation during waiting");
    pauses=0;now=0;options.cancelled=[&]{return pauses>=1;};error([&]{cancellable.sleep(100,{},options);},"E_CANCELLED");require(pauses==1,"Finite Sleep observes cancellation before the full delay");
    options.cancelled=[] {return true;};error([&]{cancellable.sleep(INT32_MAX,{},options);},"E_CANCELLED");
    for(const auto duration:{-2,INT32_MIN})error([&]{cancellable.sleep(duration,{},options);},"E_RANGE");
    try{(void)run("begin\nSleep(-2);\nend.");require(false,"Expected invalid Sleep duration");}
    catch(const abc::Error& e){require(e.code=="E_RANGE" && std::string_view(e.what())=="Sleep duration must be -1 or nonnegative" && e.russian=="Длительность Sleep должна быть равна -1 или быть неотрицательной" && e.location.line==2,"Sleep reports exact bilingual duration errors at its source location");}
    for(const auto source:{"begin Sleep(1.5);end.","begin Sleep(True);end.","begin Milliseconds(1);end.","begin var a:=Sleep(0);end."})compile_error(source,"E_TYPE");
    options={};int polls=0;options.cancelled=[&]{return ++polls>=2;};error([&]{(void)run("begin Sleep(-1);end.","",options);},"E_CANCELLED");
    now=0;int repeats=0;
    const auto tick=[&]{++repeats;now+=2'400'000;};
    require(time.benchmark(3,tick,{},{})==7.0/3.0 && repeats==3,"Benchmark truncates the total milliseconds before averaging");
    require(std::isnan(time.benchmark(0,tick,{},{})) && repeats==3,"Zero repeats skips the callback and preserves floating division by zero");
    require(std::signbit(time.benchmark(-2,tick,{},{})) && repeats==3,"Negative repeats skip the callback and preserve signed zero");
    options.cancelled=[&]{return repeats>=259;};
    error([&]{(void)time.benchmark(1000,tick,{},options);},"E_CANCELLED");
    require(repeats==259,"Benchmark checks for cancellation during repeated callbacks");
    compile_error("begin Benchmark(procedure -> begin end);end.","E_NAME");
    compile_error("uses Utils;begin Benchmark(()->1,1);end.","E_TYPE");
    error([&]{(void)run("uses Utils;begin Benchmark(nil,1);end.");},"E_NIL");
    compile_error("begin Writeln(EvalInt('1'));end.","E_NAME");
    compile_error("uses Utils;begin Writeln(EvalInt(True));end.","E_TYPE");
    error([&]{(void)run("uses Utils;begin Writeln(EvalInt('NULL'));end.");},"E_TYPE");
    error([&]{(void)run("uses Utils;begin Writeln(EvalBool('''1'''));end.");},"E_FORMAT");
    error([&]{(void)run("uses Utils;begin Writeln(EvalReal('1.0/0'));end.");},"E_DIV_ZERO");
    error([&]{(void)run("uses Utils;begin Writeln(EvalInt('IIF(TRUE,1,1.0/0)'));end.");},"E_DIV_ZERO");
    error([&]{(void)run("uses Utils;begin Writeln(EvalInt('ISNULL(1,1.0/0)'));end.");},"E_DIV_ZERO");
    error([&]{(void)run("uses Utils;begin Writeln(EvalBool('false and (1.0/0=0)'));end.");},"E_DIV_ZERO");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('SUBSTRING(''abc'',0,2)'));end.");},"E_RANGE");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('SUBSTRING(''abc'',2.0,2)'));end.");},"E_TYPE");
    error([&]{(void)run("uses Utils;begin Writeln(EvalInt('IIF(0,7,8)'));end.");},"E_TYPE");
    error([&]{(void)run("uses Utils;begin Writeln(EvalBool('''abc'' LIKE ''a%c'''));end.");},"E_FORMAT");
    error([&]{(void)run("uses Utils;begin Writeln(EvalBool('''abc'' LIKE NULL'));end.");},"E_TYPE");
    error([&]{(void)run("uses Utils;begin Writeln(EvalBool('1 IN ()'));end.");},"E_FORMAT");
    error([&]{(void)run("uses Utils;begin Writeln(EvalBool('CONVERT('' 1 '',System.Boolean)'));end.");},"E_FORMAT");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(65.0,System.Char)'));end.");},"E_TYPE");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(''AB'',System.Char)'));end.");},"E_FORMAT");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(65536,System.Char)'));end.");},"E_OVERFLOW");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(1,System.int32)'));end.");},"E_UNSUPPORTED");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(-129,System.SByte)'));end.");},"E_OVERFLOW");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(200,System.Byte)+CONVERT(56,System.Byte)'));end.");},"E_OVERFLOW");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(''18446744073709551615'',System.UInt64)+1'));end.");},"E_TYPE");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(18446744073709551616e0,System.UInt64)'));end.");},"E_OVERFLOW");
    error([&]{(void)run("uses Utils;begin Writeln(EvalBool('TRUE>FALSE'));end.");},"E_TYPE");
    compile_error("begin Writeln(Eval('1'));end.","E_NAME");
    compile_error("uses Utils;begin var value:=Eval(1);end.","E_TYPE");
    compile_error("uses System;begin var value:=new DBNull;end.","E_TYPE");
    compile_error("uses System;type Derived=class(DBNull) end;begin end.","E_TYPE");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('#2023-02-29#'));end.");},"E_FORMAT");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('##'));end.");},"E_FORMAT");
    error([&]{(void)run("uses Utils;begin Writeln(Eval('CONVERT(1,System.DateTime)'));end.");},"E_TYPE");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('#2024-01-02#-#2024-01-01#'));end.");},"E_TYPE");
    for(const auto* text:{"SUM(1)","COUNT(*)","Avg(Parent.x)","Min(x+y)","SUM(x.y)","Max(Child)","Child.x","missing+","1 IS 2"}){
        const auto source="uses Utils;begin Writeln(EvalStr('"+std::string(text)+"'));end.";
        error([&]{(void)run(source);},"E_FORMAT",text);
    }
    for(const auto* text:{"SUM(x)","AVG([a b])","Min(`x`)","Max(Child.x)","Count(Child(Rel).X)","StDev(x)",
        "Var(x)","Parent.x","Parent([R n]).x","IIF(FALSE,missing,4)","1.0/0+missing","Unknown(missing)","X.[Y]","[True]","1 IS NOT x"}){
        const auto source="uses Utils;begin Writeln(EvalStr('"+std::string(text)+"'));end.";
        error([&]{(void)run(source);},"E_NAME",text);
    }
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('LEN(missing,1)'));end.");},"E_TYPE");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('LEN()'));end.");},"E_TYPE");
    try{
        (void)run(R"(uses Utils;begin Writeln(EvalStr('[данные\]1]'));end.)");
        require(false,"Expected a missing column");
    }catch(const abc::Error& e){
        require(e.code=="E_NAME" && std::string_view(e.what()).find("[данные]1]")!=std::string_view::npos
            && e.russian.find("[данные]1]")!=std::string::npos,"Escaped Unicode column name appears in both languages");
    }
    auto evaluation=abc::compile("uses Utils;begin Writeln(Eval('1').GetType.Name);end.");
    for(auto& instruction:evaluation.code)if(instruction.op==abc::Op::utils_eval_object)
        instruction.operand=static_cast<std::size_t>(abc::Type::boolean);
    error([&]{abc::verify(evaluation);},"E_BYTECODE");
    compile_error("begin ShowMessage('hello');end.","E_NAME");
    compile_error("uses Utils;begin ShowMessage(True);end.","E_TYPE");
    error([&]{(void)run("uses Utils;begin ShowMessage('hello');end.");},"E_UI");
    std::vector<std::pair<std::u16string,std::u16string>> dialogs;
    options={};
    options.show_message=[&](std::u16string_view text,std::u16string_view caption,abc::SourceLocation){
        dialogs.emplace_back(text,caption);
    };
    result("uses Utils;procedure ShowMessage(s:string):=Write(s);"
        "begin ShowMessage('local');Utils.ShowMessage('Первое');"
        "var f:procedure(s:string;t:string):=Utils.ShowMessage; f('😀','local title');"
        "var def:procedure(s:string):=Utils.ShowMessage;def(nil);Writeln(' after');end.",
        "local after\n","",options);
    require(dialogs==std::vector<std::pair<std::u16string,std::u16string>>{
        {u"Первое",u"Сообщение"},{u"😀",u"local title"},{u"",u"Сообщение"}},
        "Both typed ShowMessage overloads support callable values and preserve title and message order");
    compile_error("begin Writeln(RecordToByteArray(128).Length);end.","E_NAME");
    compile_error("uses Utils;begin Writeln(RecordToByteArray().Length);end.","E_TYPE");
    error([&]{(void)run("uses Utils;begin Writeln(RecordToByteArray(nil).Length);end.");},"E_NIL");
    for(const auto* source:{"uses Utils;begin Writeln(RecordToByteArray('text').Length);end.",
        "uses Utils;type K=(A,B);begin Writeln(RecordToByteArray(B).Length);end.",
        "uses Utils;begin Writeln(RecordToByteArray(DateTime.Today).Length);end.",
        "uses Utils;type R=record v:string;end;begin var r:R;Writeln(RecordToByteArray(r).Length);end."})
        error([&]{(void)run(source);},"E_TYPE",source);
    error([&]{(void)run("uses Utils;type R=record d:DateTime;end;begin var r:R;r.d:=new DateTime(99,12,31);"
        "Writeln(RecordToByteArray(r).Length);end.");},"E_OVERFLOW");
    auto marshal=abc::compile("uses Utils;begin Writeln(RecordToByteArray(128).Length);end.");
    for(auto& instruction:marshal.code)if(instruction.op==abc::Op::utils_record_bytes)
        instruction.operand=static_cast<std::size_t>(abc::Type::integer);
    error([&]{abc::verify(marshal);},"E_BYTECODE");
    for(const auto* text:{"P","PT","P1DT","P1W","PT1S2M","PT1,5S","P99999999999D","00:01:00"}){
        const auto source="uses Utils;begin Writeln(EvalStr('CONVERT(''"+std::string(text)+"'',System.TimeSpan)'));end.";
        error([&]{(void)run(source);},"E_FORMAT",text);
    }
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(''P10675199DT2H48M5.4775808S'',System.TimeSpan)'));end.");},"E_OVERFLOW");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(3.5,System.TimeSpan)'));end.");},"E_TYPE");
    error([&]{(void)run("uses Utils;begin Writeln(Eval('CONVERT(1,System.DBNull)'));end.");},"E_TYPE");
    error([&]{(void)run("uses Utils;begin Writeln(EvalBool('CONVERT(1,System.TimeSpan)=CONVERT(1,System.TimeSpan)'));end.");},"E_TYPE");
    error([&]{(void)run("begin Writeln(Guid.Parse('xx'));end.");},"E_FORMAT");
    error([&]{(void)run("begin Writeln(Guid.Empty.ToString('Q'));end.");},"E_FORMAT");
    error([&]{(void)run("begin Writeln(new Guid(Arr(byte(1))));end.");},"E_RANGE");
    error([&]{(void)run("uses Utils;begin Writeln(Eval('CONVERT(7,System.Guid)'));end.");},"E_TYPE");
    error([&]{(void)run("uses Utils;begin Writeln(EvalBool('CONVERT(''00000000000000000000000000000000'',System.Guid) IN (''0'')'));end.");},"E_TYPE");
    auto guid=abc::compile("begin Writeln(Guid.Parse('00000000000000000000000000000000'));end.");
    for(auto& instruction:guid.code)if(instruction.op==abc::Op::guid_call)instruction.operand=32768;
    error([&]{abc::verify(guid);},"E_BYTECODE");
    compile_error("begin Writeln(Guid.TryParse('x',Guid.Empty));end.","E_TYPE");
    compile_error("begin var n:=0; Writeln(Guid.TryParseExact('x','N',n));end.","E_TYPE");
    error([&]{(void)run("begin Writeln(Guid.ParseExact('00000000000000000000000000000000','D'));end.");},"E_FORMAT");
    error([&]{(void)run("begin Writeln(Guid.ParseExact('00000000000000000000000000000000',nil));end.");},"E_NIL");
    const std::pair<const char*,const char*> operator_errors[]{
        {"-1 NOT IN (1)","E_TYPE"},{"2+1 NOT IN (3,5)","E_TYPE"},{"NULL NOT IN (1.0/0)","E_RANGE"},
        {"(NULL) NOT IN (1.0/0)","E_DIV_ZERO"},{"TRUE NOT","E_RANGE"},{"1 IN (1) = TRUE","E_UNSUPPORTED"},
        {"1 IS (NULL)","E_FORMAT"},{"1 IS NULL = NULL","E_FORMAT"},{"1 BETWEEN 0 AND 2","E_UNSUPPORTED"},
        {"1 & 1","E_UNSUPPORTED"},{"10%7/2","E_TYPE"}};
    for(const auto& [text,code]:operator_errors){
        const auto source="uses Utils;begin Writeln(EvalStr('"+std::string(text)+"'));end.";
        error([&]{(void)run(source);},code,text);
    }
    for(const auto* name:{"System.Int32, System"," System.Int32 ","System.int32, mscorlib",
        "System.Int32 , mscorlib","System.Int32[?]","System.NoSuch[]"}){
        const auto source="uses Utils;begin Writeln(EvalStr('CONVERT(NULL,''"+std::string(name)+"'')'));end.";
        error([&]{(void)run(source);},"E_UNSUPPORTED",name);
    }
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(''abc'',''System.Byte[]'')'));end.");},"E_TYPE");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(1.0/0,''System.NoSuch'')'));end.");},"E_DIV_ZERO");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(missing,''System.NoSuch'')'));end.");},"E_NAME");
    for(const auto* text:{"2024-02-29T00:00:00+14:01","0001-01-01T00:00:00+00:01",
        "9999-12-31T23:59:59-01:00","2023-02-29T00:00:00Z"}){
        const auto source="begin Writeln(DateTimeOffset.Parse('"+std::string(text)+"'));end.";
        error([&]{(void)run(source);},"E_FORMAT",text);
    }
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(0,System.DateTimeOffset)'));end.");},"E_TYPE");
    error([&]{(void)run("begin Writeln(DateTimeOffset.MinValue.ToOffset(TimeSpan.FromSeconds(1)));end.");},"E_RANGE");
    auto date_offset=abc::compile("begin Writeln(DateTimeOffset.Parse('2024-02-29T12:00Z'));end.");
    for(auto& instruction:date_offset.code)if(instruction.op==abc::Op::date_offset_call)instruction.operand=32768;
    error([&]{abc::verify(date_offset);},"E_BYTECODE");
    error([&]{(void)run("uses System.Data.SqlTypes;begin Writeln(SqlInt32.Null.Value);end.");},"E_NIL","SQL Null");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(5,System.Data.SqlTypes.SqlByte)'));end.");},"E_TYPE");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(CONVERT(5,System.Data.SqlTypes.SqlInt32),System.String)'));end.");},
        "E_TYPE");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(NULL,''System.Data.SqlTypes.SqlInt32, System.Data'')'));end.");},
        "E_UNSUPPORTED");
    auto sql_scalar=abc::compile("uses System.Data.SqlTypes;begin Writeln(SqlInt32.MinValue.Value);end.");
    for(auto& instruction:sql_scalar.code)if(instruction.op==abc::Op::sql_scalar_call)instruction.operand=32768;
    error([&]{abc::verify(sql_scalar);},"E_BYTECODE");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(2147483647,System.Data.SqlTypes.SqlInt32)+1'));end.");},
        "E_OVERFLOW");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(5,System.Data.SqlTypes.SqlInt32)/0'));end.");},
        "E_DIV_ZERO");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(True,System.Data.SqlTypes.SqlBoolean) OR False'));end.");},
        "E_TYPE");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(5,System.Data.SqlTypes.SqlInt32)%2e0'));end.");},
        "E_TYPE");
    error([&]{(void)run("uses System.Data.SqlTypes;begin Writeln(SqlDecimal.MaxValue.Value.ToString);end.");},"E_OVERFLOW");
    error([&]{(void)run("uses System.Data.SqlTypes;begin Writeln(SqlDecimal.Parse('1e2').Precision);end.");},"E_FORMAT");
    error([&]{(void)run("uses System.Data.SqlTypes;begin Writeln(SqlDecimal.Null.Data.Length);end.");},"E_NIL","SQL Null");
    error([&]{(void)run("uses System.Data.SqlTypes;begin Writeln(SqlDecimal.Divide(SqlDecimal.Parse('1'),"
        "SqlDecimal.Parse('0')).ToString);end.");},"E_DIV_ZERO");
    auto sql_decimal=abc::compile("uses System.Data.SqlTypes;begin Writeln(SqlDecimal.MaxValue.Precision);end.");
    for(auto& instruction:sql_decimal.code)if(instruction.op==abc::Op::sql_decimal_call)instruction.operand=32768;
    error([&]{abc::verify(sql_decimal);},"E_BYTECODE");
    error([&]{(void)run("uses System.Data.SqlTypes;begin Writeln(SqlMoney.Parse('922337203685477.58075').ToString);end.");},
        "E_OVERFLOW");
    error([&]{(void)run("uses System.Data.SqlTypes;begin Writeln(SqlMoney.MaxValue.ToInt32);end.");},"E_OVERFLOW");
    error([&]{(void)run("uses System.Data.SqlTypes;begin Writeln(SqlMoney.Parse('NaN').ToString);end.");},"E_FORMAT");
    error([&]{(void)run("uses System.Data.SqlTypes;begin Writeln(SqlMoney.Divide(SqlMoney.Zero,SqlMoney.Zero));end.");},
        "E_DIV_ZERO");
    auto sql_money=abc::compile("uses System.Data.SqlTypes;begin Writeln(SqlMoney.Zero.ToInt64);end.");
    for(auto& instruction:sql_money.code)if(instruction.op==abc::Op::sql_money_call)instruction.operand=32768;
    error([&]{abc::verify(sql_money);},"E_BYTECODE");
    error([&]{(void)run("uses System.Data.SqlTypes;begin Writeln(SqlDateTime.Parse('1752-12-31T23:59:59.999'));end.");},
        "E_RANGE");
    error([&]{(void)run("uses System.Data.SqlTypes;begin Writeln(new SqlDateTime(0,25920000));end.");},"E_OVERFLOW");
    error([&]{(void)run("uses System.Data.SqlTypes;begin Writeln(SqlDateTime.Null.TimeTicks);end.");},"E_NIL","SQL Null");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('#2024-02-29#=CONVERT(#2024-02-29#,System.Data.SqlTypes.SqlDateTime)'));end.");},
        "E_TYPE");
    auto sql_date_time=abc::compile("uses System.Data.SqlTypes;begin Writeln(SqlDateTime.MaxValue.TimeTicks);end.");
    for(auto& instruction:sql_date_time.code)if(instruction.op==abc::Op::sql_date_time_call)instruction.operand=32768;
    error([&]{abc::verify(sql_date_time);},"E_BYTECODE");
    error([&]{(void)run("uses System.Data.SqlTypes;begin Writeln(SqlGuid.Parse('NULL').ToString);end.");},"E_FORMAT");
    error([&]{(void)run("uses System.Data.SqlTypes;begin Writeln(SqlGuid.Null.Value);end.");},"E_NIL","SQL Null");
    error([&]{(void)run("uses System.Data.SqlTypes;begin Writeln(SqlGuid.Null.ToByteArray.Length);end.");},"E_NIL","SQL Null");
    auto sql_guid=abc::compile("uses System.Data.SqlTypes;begin Writeln(SqlGuid.Null.GetHashCode);end.");
    for(auto& instruction:sql_guid.code)if(instruction.op==abc::Op::sql_guid_call)instruction.operand=32768;
    error([&]{abc::verify(sql_guid);},"E_BYTECODE");
    error([&]{(void)run("uses System.Data.SqlTypes;begin Writeln(SqlBinary.Null.Length);end.");},"E_NIL","SQL Null");
    error([&]{(void)run("uses System.Data.SqlTypes;begin var b:=new SqlBinary(new byte[0]);Writeln(b[0]);end.");},"E_BOUNDS");
    error([&]{(void)run("uses Utils;begin Writeln(EvalStr('CONVERT(''01'',System.Data.SqlTypes.SqlBinary)'));end.");},"E_TYPE");
    auto sql_binary=abc::compile("uses System.Data.SqlTypes;begin Writeln(SqlBinary.Null.GetHashCode);end.");
    for(auto& instruction:sql_binary.code)if(instruction.op==abc::Op::sql_binary_call)instruction.operand=32768;
    error([&]{abc::verify(sql_binary);},"E_BYTECODE");
}

void countries_library() {
    result("uses Countries;begin var c:=new Country(nil,'',-4,'a,b');Writeln(c.ToString);end.","(nil,,-4,a,b)\n");
    compile_error("uses Countries;begin var c:Country;c.Население:=1;end.","E_TYPE");
    compile_error("uses Countries;begin Writeln(ЗаполнитьМассивСтран(1));end.","E_TYPE");
    compile_error("uses Countries;begin var c:=new Country('A','B','123','D');end.","E_TYPE");
    compile_error("begin var c:Countries.Country;end.","E_TYPE");
    runtime_error("uses Countries;begin var c:Country;Writeln(c.Название);end.","E_NIL");
    auto program=abc::compile("uses Countries;begin Writeln(ЗаполнитьМассивСтран.Length);end.");
    for(auto& instruction:program.code)if(instruction.op==abc::Op::countries_call)instruction.operand=32768;
    error([&]{abc::verify(program);},"E_BYTECODE");
}

void sequence_text_and_flatten() {
    result("begin Writeln(Seq(1,2,3).JoinToString,'|',JoinToString(Arr(1,2,3),','));Writeln(PABCSystem.JoinIntoString(Seq(1,2),nil));Writeln('abc'.JoinToString,'|',Arr('a','b').JoinIntoString('-'));Writeln(Seq(True,False).JoinToString(':'));end.","1 2 3|1,2,3\n12\nabc|a-b\nTrue:False\n");
    result("begin var a:=Arr(nil,'abc','',nil);Writeln('[',a.JoinToString('|'),'] [',a.JoinToString,'] [',a.JoinToString(nil),']');Writeln(new integer[0].JoinToString.Length);var l:=new List<integer>;l.Add(4);l.Add(5);Writeln(l.JoinToString('/'));end.","[|abc||] [ abc  ] [abc]\n0\n4/5\n");
    result("begin Writeln(Seq(1.5,2.0).JoinToString(','));Writeln(Seq(123bi,-456bi).JoinToString(','));var a:=Arr(uint64(18446744073709551615),uint64(0));Writeln(a.JoinToString(','));var s:=#55356#57101;Writeln(s.JoinToString=s);end.","1.5,2\n123,-456\n18446744073709551615,0\nTrue\n");
    result("function S:sequence of integer;begin Write('S');Result:=SeqGen(3,i->begin Write(i);Result:=i;end);end;function D:string;begin Write('D');Result:='|';end;begin Writeln(JoinToString(S(),D()));end.","SD0120|1|2\n");
    result("begin Writeln(Seq(Seq(1,2),Seq(3)).Flatten.ToArray);Writeln(Flatten(Arr(Arr(1),Arr(2,3))).ToArray);Writeln(PABCSystem.Flatten(Seq('abc','','de')).JoinToString);var a:=new List<integer>;a.Add(7);a.Add(8);var b:=new List<integer>;b.Add(9);Writeln(Arr(a,b).Flatten.ToArray);end.","[1,2,3]\n[1,2,3]\nabcde\n[7,8,9]\n");
    result("begin var calls:=0;var s:=SeqGen(2,i->begin Inc(calls);Result:=Seq(i,i+1);end).Flatten;Writeln(s.Take(1).ToArray,' ',calls);Writeln(s.Count,' ',calls);Writeln(s.ToArray,' ',calls);end.","[0] 1\n4 3\n[0,1,1,2] 5\n");
    result("type R=record n:integer;a:array of integer;end;begin var r:R;r.n:=1;r.a:=Arr(2);var rows:=Arr&<array of R>(Arr(r));var s:=rows.Flatten;var a:=s.ToArray;a[0].n:=9;a[0].a[0]:=7;Writeln(rows[0][0].n,' ',r.a[0]);end.","1 7\n");
    result("type A=array of integer;begin var a:=new A[0];Writeln(a.Flatten.Count);var n:A:=nil;Writeln(Arr&<A>(n).Flatten.Take(0).Count);end.","0\n0\n");
    result("begin var l:=new List<sequence of integer>;l.Add(SeqGen(2,i->begin if i=0 then l.Add(Seq(9));Result:=i;end));Writeln(l.Flatten.Take(1).ToArray,' ',l.Count);end.","[0] 2\n");
    for(const auto source:{"begin var s:sequence of integer:=nil;s.JoinToString;end.","begin var a:array of integer:=nil;a.JoinIntoString(',');end.","begin var l:List<integer>:=nil;l.JoinToString;end.","type A=array of integer;begin var s:sequence of A:=nil;s.Flatten.Take(0).Count;end.","type A=array of integer;begin var a:A:=nil;Arr&<A>(a).Flatten.Count;end.","begin var s:string:=nil;Arr(s).Flatten.Count;end."})runtime_error(source,"E_NIL");
    runtime_error("begin var l:=Arr(1,2).ToList;var s:=l.Select(x->begin l.Add(3);Result:=x;end);s.JoinToString;end.","E_MODIFIED");
    runtime_error("begin Range(2147483647,2147483647,1).JoinToString;end.","E_OVERFLOW");
    for(const auto source:{"begin Seq(1).JoinToString(1);end.","begin Seq(1).JoinToString(',',':');end.","begin Seq(1).Flatten;end.","begin new integer[1,1].Flatten;end."})compile_error(source,"E_TYPE");
    {
        const auto p=abc::compile("function S:sequence of integer;begin Write('S');Result:=nil;end;function D:string;begin Write('D');Result:='|';end;begin JoinToString(S(),D());end.");std::istringstream in;std::ostringstream out;error([&]{abc::execute(p,in,out);},"E_NIL");require(out.str()=="SD","Join evaluates source and delimiter before opening a nil source");
    }
    abc::ExecutionOptions options;options.instruction_limit=100;
    error([&]{(void)run("begin 0.Iterate(x->x+1).JoinToString;end.","",options);},"E_LIMIT");
    options={};error([&]{(void)run("begin SeqFill(2,StringOfChar('x',524288)).JoinToString;end.","",options);},"E_LIMIT");
    options={};options.call_limit=1;error([&]{(void)run("function F:integer;begin Result:=Seq(Seq(1)).Flatten.Count;end;begin F();end.","",options);},"E_LIMIT");
    const auto p=abc::compile("begin Seq(1,2).JoinToString;end.");const auto op=std::find_if(p.code.begin(),p.code.end(),[](const auto& v){return v.op==abc::Op::sequence_join;});
    abc::Values values{p,1000};auto s=abc::sequence_repeat(values,op->type,100,std::int32_t{1});options={};options.instruction_limit=3;
    error([&]{(void)abc::sequence_join(values,s,std::u16string{u","},options);},"E_LIMIT");options={};options.cancelled=[] {return true;};error([&]{(void)abc::sequence_join(values,s,std::u16string{},options);},"E_CANCELLED");
    for(int kind=0;kind<2;++kind){auto bad=p;for(auto& v:bad.code)if(v.op==abc::Op::sequence_join){if(kind==0)v.operand=1;else v.type=abc::Type::integer;}error([&]{abc::verify(bad);},"E_BYTECODE");}
}

void list_bulk_ranges() {
    result("begin var l:=Arr(1,2).ToList;l.AddRange(Arr(3,4));l.InsertRange(1,Arr(7,8));Writeln(l);var s:=SeqGen(2,i->i+5);l.AddRange(s);l.InsertRange(0,SeqGen(2,i->i+9));Writeln(l);end.","[1,7,8,2,3,4]\n[9,10,1,7,8,2,3,4,5,6]\n");
    result("begin var l:=Arr(1,2,3).ToList;l.AddRange(l);Writeln(l);var m:=Arr(1,2,3).ToList;m.InsertRange(2,m);Writeln(m);var n:=Arr(1,2,3).ToList;n.InsertRange(1,n.AsEnumerable);Writeln(n);end.","[1,2,3,1,2,3]\n[1,2,1,2,3,3]\n[1,1,2,3,2,3]\n");
    result("begin var l:=new List<char>;l.AddRange('abc');l.InsertRange(1,'XY');Writeln(l);var s:=#55356#57101;l.AddRange(s);Writeln(l.Count,' ',Ord(l[5]),' ',Ord(l[6]));end.","[a,X,Y,b,c]\n7 55356 57101\n");
    result("begin var calls:=0;var l:=new List<integer>;l.AddRange(SeqGen(3,i->begin Inc(calls);Result:=i;end));Writeln(l,' ',calls);var m:=Arr(9).ToList;m.InsertRange(0,SeqGen(2,i->begin m.Add(100+i);Result:=i+1;end));Writeln(m);end.","[0,1,2] 3\n[1,2,9,100,101]\n");
    result("begin var l:=Arr(9).ToList;l.AddRange(SeqGen(2,i->begin if i=1 then l.Clear;Result:=i;end));Writeln(l);end.","[1]\n");
    result("type R=record n:integer;a:array of integer;end;begin var r:R;r.n:=1;r.a:=Arr(2);var a:=Arr(r);var l:=new List<R>;l.AddRange(a);l.InsertRange(0,l);l[0].n:=9;l[0].a[0]:=7;Writeln(l[1].n,' ',a[0].n,' ',r.a[0]);end.","1 1 7\n");
    runtime_error("begin var l:=Arr(1,2).ToList;foreach var x in l do begin l.AddRange(new integer[0]);l.InsertRange(0,Seq(1).Where(v->False));Write(x);end;end.","E_MODIFIED");
    for(int size=0;size<=5;++size)for(int index=0;index<=size;++index) {
        std::ostringstream expected;for(int i=1;i<=index;++i)expected<<i<<' ';for(int i=1;i<=size;++i)expected<<i<<' ';for(int i=index+1;i<=size;++i)expected<<i<<' ';
        result("begin var l:=Range(1,"+std::to_string(size)+").ToList;l.InsertRange("+std::to_string(index)+",l);foreach var x in l do Write(x,' ');end.",expected.str());
    }
    for(const auto source:{"begin var l:=new List<integer>;l.AddRange(nil);end.","begin var l:=new List<integer>;l.InsertRange(-1,nil);end.","begin var l:List<integer>:=nil;l.AddRange(Arr(1));end.","begin var l:=new List<char>;var s:string:=nil;l.InsertRange(-1,s);end."})runtime_error(source,"E_NIL");
    for(const auto source:{"begin var l:=new List<integer>;l.InsertRange(-1,new integer[0]);end.","begin var l:=new List<integer>;l.InsertRange(1,Seq(1));end.","begin var l:=Arr(9).ToList;l.InsertRange(1,SeqGen(2,i->begin if i=1 then l.Clear;Result:=i;end));end."})runtime_error(source,"E_RANGE");
    for(const auto source:{"begin var l:=Arr(1).ToList;foreach var x in l do l.AddRange(Arr(2));end.","begin var l:=Arr(1).ToList;foreach var x in l do l.InsertRange(0,Arr(2));end.","begin var l:=Arr(1,2).ToList;l.AddRange(l.Where(x->True));end.","type R=record n:integer;end;begin var r:R;var l:=new List<R>;l.AddRange(Arr(r));foreach var x in l do l[0].n:=1;end."})runtime_error(source,"E_MODIFIED");
    for(const auto source:{"begin var l:=new List<integer>;l.AddRange(Arr(1.5));end.","begin var l:=new List<string>;l.AddRange('abc');end.","begin var l:=new List<integer>;l.InsertRange(0,1);end.","begin var l:=new List<integer>;l.AddRange;end.","begin var l:=new List<integer>;l.InsertRange(0);end."})compile_error(source,"E_TYPE");
    {
        const auto p=abc::compile("begin var l:=new List<integer>;l.AddRange(SeqGen(3,i->begin if i=2 then begin Writeln(l);Assert(False);end;Result:=i;end));end.");std::istringstream in;std::ostringstream out;
        error([&]{abc::execute(p,in,out);},"E_ASSERT");require(out.str()=="[0,1]\n","AddRange streams and keeps prior additions before a later source failure");
    }
    {
        const auto p=abc::compile("function L:List<integer>;begin Write('L');Result:=nil;end;function I:integer;begin Write('I');Result:=-1;end;function S:sequence of integer;begin Write('S');Result:=Seq(1);end;begin L().InsertRange(I(),S());end.");std::istringstream in;std::ostringstream out;
        error([&]{abc::execute(p,in,out);},"E_NIL");require(out.str()=="LIS","InsertRange evaluates receiver, index and source before instance nil check");
    }
    const auto p=abc::compile("begin var l:=new List<integer>;l.InsertRange(0,Arr(1,2));end.");const auto op=std::find_if(p.code.begin(),p.code.end(),[](const auto& v){return v.op==abc::Op::list_bulk;});
    abc::Values values{p,1000};auto target=values.array(op->type,3),input=values.array(static_cast<abc::Type>(op->operand>>1),2);abc::ExecutionOptions options;options.instruction_limit=1;
    error([&]{abc::list_bulk(values,target,input,true,0,options);},"E_LIMIT");require(target->items.size()==3 && target->version==0,"Optimized range shift work is checked before mutating target");
    options={};options.cancelled=[] {return true;};error([&]{abc::list_bulk(values,target,input,false,0,options);},"E_CANCELLED");
    options={};options.allocation_limit=50;error([&]{(void)run("begin var l:=new List<integer>;l.AddRange(0.Iterate(x->x+1));end.","",options);},"E_LIMIT");
    for(const auto source:{"begin var l:=new List<integer>;l.AddRange(Arr(1));end.","begin var l:=new List<integer>;l.InsertRange(0,SeqGen(2,i->i));end."}) {
        const auto good=abc::compile(source);for(int kind=0;kind<3;++kind){auto bad=good;for(auto& instruction:bad.code)if(instruction.op==abc::Op::list_bulk){if(kind==0)instruction.operand=std::numeric_limits<std::size_t>::max();if(kind==1)instruction.operand&=1;if(kind==2)instruction.type=abc::Type::integer;}error([&]{abc::verify(bad);},"E_BYTECODE");}
    }
}

void list_search_and_ranges() {
    result("begin var l:=Arr(1,2,1).ToList;l.Insert(0,4);l.Insert(l.Count,5);Writeln(l);Writeln(l.Remove(1),' ',l.Remove(9),' ',l);Writeln(l.IndexOf(1),' ',l.LastIndexOf(1),' ',l.IndexOf(2,1),' ',l.IndexOf(5,1,3));var c:=l.GetRange(1,2);Writeln(c);l.RemoveRange(1,2);Writeln(l,' ',c);end.","[4,1,2,1,5]\nTrue False [4,2,1,5]\n2 2 1 3\n[2,1]\n[4,5] [2,1]\n");
    result("begin var l:=Arr(1,2,1,3,1).ToList;Writeln(l.IndexOf(1),' ',l.IndexOf(1,1),' ',l.IndexOf(1,1,1));Writeln(l.LastIndexOf(1),' ',l.LastIndexOf(1,3),' ',l.LastIndexOf(1,3,1),' ',l.LastIndexOf(1,2,3));Writeln(l.IndexOf(1,l.Count,0),' ',l.LastIndexOf(1,0,0));end.","0 2 -1\n4 2 -1 2\n-1 -1\n");
    result("begin var l:=new List<integer>;Writeln(l.IndexOf(1),' ',l.LastIndexOf(1),' ',l.IndexOf(1,0),' ',l.IndexOf(1,0,0));Writeln(l.LastIndexOf(1,-1),' ',l.LastIndexOf(1,-2),' ',l.LastIndexOf(1,99,-99),' ',l.LastIndexOf(1,-2147483648,2147483647));Writeln(l.GetRange(0,0).Count,' ',l.Remove(1));l.RemoveRange(0,0);l.Insert(0,7);Writeln(l);end.","-1 -1 -1 -1\n-1 -1 -1 -1\n0 False\n[7]\n");
    result("begin var l:=new List<string>;l.Add(nil);l.Add('abc');l.Add(nil);Writeln(l.IndexOf(nil),' ',l.LastIndexOf(nil));Writeln(l.Remove(nil),' ',l);end.","0 2\nTrue [abc,nil]\n");
    result("type R=record n:integer;a:array of integer;end;begin var r:R;r.n:=1;r.a:=Arr(2);var l:=new List<R>;l.Insert(0,r);r.n:=9;var c:=l.GetRange(0,1);c[0].n:=7;c[0].a[0]:=8;Writeln(l[0].n,' ',c[0].n,' ',r.a[0]);Writeln(l.Remove(c[0]),' ',l.Remove(l[0]),' ',l.Count);end.","1 7 8\nFalse True 0\n");
    result("begin var a:=Arr(1);var b:=Arr(1);var l:=new List<array of integer>;l.Add(a);Writeln(l.IndexOf(b),' ',l.IndexOf(a),' ',l.Remove(b),' ',l.Remove(a));end.","-1 0 False True\n");
    result("begin var l:=Arr(1,2,3).ToList;foreach var x in l do begin l.Remove(9);l.RemoveRange(l.Count,0);var a:=l.GetRange(0,1);Write(x);end;end.","123");
    for(int size=0;size<=5;++size) {
        const auto head="begin var l:=Range(0,"+std::to_string(size-1)+").ToList;";
        for(int start=0;start<=size;++start) for(int count=0;count<=size-start;++count) {
            std::ostringstream expected;for(int i=start;i<start+count;++i)expected<<i<<' ';
            result(head+"foreach var x in l.GetRange("+std::to_string(start)+","+std::to_string(count)+") do Write(x,' ');end.",expected.str());
        }
    }
    for(const auto source:{
        "begin var l:=new List<integer>;l.Insert(-1,1);end.","begin var l:=new List<integer>;l.Insert(1,1);end.",
        "begin var l:=Arr(1).ToList;l.GetRange(-1,0);end.","begin var l:=Arr(1).ToList;l.GetRange(0,-1);end.","begin var l:=Arr(1).ToList;l.GetRange(2,0);end.",
        "begin var l:=Arr(1).ToList;l.RemoveRange(0,2);end.","begin var l:=Arr(1).ToList;l.IndexOf(1,-1);end.","begin var l:=Arr(1).ToList;l.IndexOf(1,2);end.",
        "begin var l:=Arr(1).ToList;l.IndexOf(1,0,2);end.","begin var l:=new List<integer>;l.LastIndexOf(1,0);end.",
        "begin var l:=Arr(1).ToList;l.LastIndexOf(1,-1);end.","begin var l:=Arr(1).ToList;l.LastIndexOf(1,0,-1);end.","begin var l:=Arr(1).ToList;l.LastIndexOf(1,0,2);end."})runtime_error(source,"E_RANGE");
    for(const auto source:{"begin var l:List<integer>:=nil;l.Remove(1);end.","begin var l:List<integer>:=nil;l.Insert(-1,1);end.","begin var l:List<integer>:=nil;l.GetRange(-1,-1);end.","begin var l:List<integer>:=nil;l.LastIndexOf(1,-1,-1);end."})runtime_error(source,"E_NIL");
    for(const auto source:{"begin var l:=Arr(1).ToList;foreach var x in l do l.Remove(x);end.","begin var l:=Arr(1).ToList;foreach var x in l do l.Insert(0,2);end.","begin var l:=Arr(1).ToList;foreach var x in l do l.RemoveRange(0,1);end.","type R=record n:integer;end;begin var r:R;var l:=new List<R>;l.Add(r);var c:=l.GetRange(0,1);foreach var x in c do c[0].n:=9;end."})runtime_error(source,"E_MODIFIED");
    for(const auto source:{"begin var l:=new List<integer>;l.Remove('abc');end.","begin var l:=new List<integer>;l.Insert(0,'abc');end.","begin var l:=new List<integer>;l.GetRange(1);end.","begin var l:=new List<integer>;l.IndexOf(1,0,1,2);end."})compile_error(source,"E_TYPE");
    const std::array<std::string_view,6> calls{"GetRange(-1,-1)","GetRange(99,-1)","GetRange(99,0)","IndexOf(1,-1,-1)","IndexOf(1,99,-1)","LastIndexOf(1,99,-1)"};
    const std::array<std::string_view,6> messages{"List index is outside the allowed range","List count is outside the allowed range","List index and count do not specify a valid range","List count is outside the allowed range","List index is outside the allowed range","List count is outside the allowed range"};
    for(std::size_t i=0;i<calls.size();++i) {
        try{(void)run("begin\n var l:=Arr(1).ToList;l."+std::string(calls[i])+";\nend.");require(false,"Expected a List range diagnostic");}
        catch(const abc::Error& e){require(e.code=="E_RANGE" && std::string_view(e.what())==messages[i] && !e.russian.empty() && e.location.line==2,"List range error priority, bilingual text and source location");}
    }
    {
        const auto p=abc::compile("function L:List<integer>;begin Write('L');Result:=nil;end;function I:integer;begin Write('I');Result:=-1;end;function V:integer;begin Write('V');Result:=1;end;begin L().Insert(I(),V());end.");std::istringstream in;std::ostringstream out;
        error([&]{abc::execute(p,in,out);},"E_NIL");require(out.str()=="LIV","List method evaluates receiver, index and value before nil access");
    }
    const auto p=abc::compile("begin var l:=new List<integer>;l.Remove(1);end.");
    const auto operation=std::find_if(p.code.begin(),p.code.end(),[](const auto& op){return op.op==abc::Op::list_operation;});
    abc::Values values{p,10000};auto l=values.array(operation->type,1000);std::array<abc::Value,1> needle{std::int32_t{9}};abc::ExecutionOptions options;options.instruction_limit=50;
    error([&]{(void)abc::list_operation(values,l,abc::ListOperation::index,needle,options);},"E_LIMIT");
    const std::array<abc::Value,2> insert{std::int32_t{0},std::int32_t{7}};const auto version=l->version;
    error([&]{(void)abc::list_operation(values,l,abc::ListOperation::insert,insert,options);},"E_LIMIT");require(l->items.size()==1000 && l->version==version,"List shift quota is checked before insertion mutates storage");
    options={};options.cancelled=[] {return true;};error([&]{(void)abc::list_operation(values,l,abc::ListOperation::index,needle,options);},"E_CANCELLED");
    for(const auto source:{"begin var l:=new List<integer>;l.Remove(1);end.","begin var l:=new List<integer>;l.Insert(0,1);end.","begin var l:=new List<integer>;l.GetRange(0,0);end.","begin var l:=new List<integer>;l.IndexOf(1,0,0);end.","begin var l:=new List<integer>;l.LastIndexOf(1,-1,-1);end."}) {
        const auto good=abc::compile(source);
        for(int kind=0;kind<4;++kind){auto bad=good;for(auto& op:bad.code)if(op.op==abc::Op::list_operation){if(kind==0)op.operand=std::numeric_limits<std::size_t>::max();if(kind==1)op.operand=(op.operand&~std::size_t{15})|15;if(kind==2)op.operand=(static_cast<std::size_t>(abc::Type::real)<<4)|(op.operand&15);if(kind==3)op.type=abc::Type::integer;}error([&]{abc::verify(bad);},"E_BYTECODE");}
    }
}

void collection_replace_and_copy() {
    result("begin var a:=Arr(1,2,1); Writeln(a.Replace(1,7)=a,' ',a); Writeln(Replace(a,7,8)); Writeln(PABCSystem.Replace(a,8,9)); var b:=Copy(a); b[0]:=3; Writeln(a,' ',b,' ',a=b); end.","True [7,2,7]\n[8,2,8]\n[9,2,9]\n[9,2,9] [3,2,9] False\n");
    result("begin var l:=new List<string>; l.Add('abc'); l.Add(nil); l.Add('abc'); Writeln(l.Replace('abc','xyz')=l,' ',l); Writeln(l.Replace(nil,'ok')); var c:=Copy(l); c[0]:='new'; Writeln(l,' ',c,' ',c=l); var n:List<integer>:=nil; Writeln(Copy(n)=nil); end.","True [xyz,nil,xyz]\n[xyz,ok,xyz]\n[xyz,ok,xyz] [new,ok,xyz] False\nTrue\n");
    result("begin var m:=Matr(2,2,1,2,3,4); var c:=m.Copy; c[0,0]:=9; Writeln(m,' ',c); var a:=new integer[2147483647,0]; var b:=new integer[0,2147483647]; Writeln(Copy(a).Size,' ',b.Copy.Size); end.","[[1,2],[3,4]] [[9,2],[3,4]]\n(2147483647,0) (0,2147483647)\n");
    result("type R=record n:integer; a:array of integer; end; begin var r:R;r.n:=1;r.a:=Arr(2);var a:=Arr(r,r);var old:=a[0];var value:=r;value.n:=7;Writeln(a.Replace(old,value));a[0].n:=9;Writeln(a[1].n,' ',r.n);var c:=a.Copy;c[0].n:=4;c[0].a[0]:=8;Writeln(a[0].n,' ',a[1].a[0]);end.","[(7,[2]),(7,[2])]\n7 1\n9 8\n");
    result("type R=record n:integer; end;procedure Change(var n:integer;a:array of R;oldValue,newValue:R);begin a.Replace(oldValue,newValue);Inc(n);end;begin var r:R;r.n:=1;var v:R;v.n:=5;var a:=Arr(r);Change(a[0].n,a,r,v);Writeln(a[0].n);end.","6\n");
    result("begin var a:=Arr(1);var b:=Arr(1);var values:=Arr(a,a,b);values.Replace(a,b);Writeln(values[0]=b,' ',values[1]=b,' ',values[2]=b);var copy:=Copy(values);copy[0][0]:=9;Writeln(b[0]);end.","True True True\n9\n");
    result("type R=record n:integer; end;begin var r:R;r.n:=1;var l:=new List<R>;l.Add(r);var c:=Copy(l);c[0].n:=9;Writeln(l[0].n,' ',c[0].n);end.","1 9\n");
    result("begin var l:=new List<integer>;l.Add(1);l.Add(2);foreach var x in l do begin l.Replace(9,7);Write(x);end;Writeln;var c:=Copy(l);foreach var x in c do begin l[0]:=9;Write(x);end;end.","12\n12");
    result("begin var a:=new integer[0];var l:=new List<integer>;Writeln(a.Replace(1,2).Length,' ',l.Replace(1,2).Count,' ',Copy(l)=l);end.","0 0 False\n");
    result("var log:string;var a:array of integer;function A1:array of integer;begin log:=log+'A';Result:=a;end;function OldValue:integer;begin log:=log+'O';Result:=1;end;function NewValue:integer;begin log:=log+'N';Result:=7;end;begin a:=Arr(1);Replace(A1(),OldValue(),NewValue());Writeln(a,' ',log);end.","[7] AON\n");
    for (const auto source:{"begin var a:array of integer:=nil;Copy(a);end.","begin var a:array[,] of integer:=nil;a.Copy;end.","begin var a:array of integer:=nil;a.Replace(1,2);end.","begin var l:List<integer>:=nil;Replace(l,1,2);end."}) runtime_error(source,"E_NIL");
    runtime_error("begin var l:=new List<integer>;l.Add(1);foreach var x in l do l.Replace(1,1);end.","E_MODIFIED");
    runtime_error("type R=record n:integer;end;begin var r:R;var l:=new List<R>;l.Add(r);var c:=Copy(l);foreach var x in c do c[0].n:=1;end.","E_MODIFIED");
    for (const auto source:{"begin Arr(1).Replace(1,'abc');end.","begin new integer[1,1].Replace(0,1);end.","begin Seq(1).Replace(1,2);end.","begin Arr(1).Replace(1);end."})compile_error(source,"E_TYPE");
    abc::ExecutionOptions options;options.instruction_limit=50;
    error([&]{(void)run("begin var a:=new integer[1000];Copy(a);end.","",options);},"E_LIMIT");
    error([&]{(void)run("begin var a:=new integer[1000];a.Replace(0,1);end.","",options);},"E_LIMIT");
    options={};int polls=0;options.cancelled=[&]{return ++polls>=2;};
    error([&]{(void)run("begin var a:=new integer[1000];Copy(a);end.","",options);},"E_CANCELLED");
    options={};options.allocation_limit=30;
    error([&]{(void)run("begin var a:=new integer[20];Copy(a);end.","",options);},"E_LIMIT");
    for (const auto source:{"begin Arr(1).Replace(1,2);end.","begin var l:=new List<integer>;Copy(l);end."}) {
        const auto good=abc::compile(source);auto bad=good;
        for(auto& op:bad.code) if(op.op==abc::Op::collection_operation) op.operand=(op.operand&~std::size_t{7})|7;
        else if(op.op==abc::Op::array_copy)op.operand=1;
        error([&]{abc::verify(bad);},"E_BYTECODE");
    }
}

void conditional_expressions_language() {
    result("begin Writeln(if True then 1 else 2); Writeln(False ? 1 : 2); Writeln(if False then 1 else if True then 2 else 3); Writeln(True ? (False ? 1 : 2) : 3); Writeln(1+(if True then 2 else 3)*4); end.","1\n2\n2\n2\n9\n");
    result("var log:string; function C:boolean; begin log:=log+'C'; Result:=False; end; function V(c:char):integer; begin log:=log+c; Result:=Ord(c); end; begin var x:=if C then V('A') else V('B'); Writeln(x,' ',log); end.","66 CB\n");
    result("begin Writeln(if True then 7 else 1 div 0); Writeln(False ? 1 div 0 : 8); Writeln((if True then Arr(1) else new integer[-1]).Length); Writeln(True ? 'abc' : nil); Writeln((if False then 'abc' else nil)=nil); end.","7\n8\n1\nabc\nTrue\n");
    result("begin var a:=Arr(1); var b:=Arr(2); var c:=if False then a else b; c[0]:=9; Writeln(a,' ',b,' ',c=b); var n:=True ? nil : a; Writeln(n=nil); var s:=if True then 'abc' else Seq('x'); Writeln(s.ToArray); end.","[1] [9] True\nTrue\n[a,b,c]\n");
    result("type R=record x:integer; a:array of integer; end; begin var r:R;r.x:=1;r.a:=Arr(2);var s:=r;s.x:=3;var t:=if True then r else s;t.x:=9;t.a[0]:=8;Writeln(r.x,' ',s.x,' ',r.a[0]);end.","1 3 8\n");
    result("function Add(x:integer):integer;begin Result:=x+1;end;function Sub(x:integer):integer;begin Result:=x-1;end;begin var f:integer->integer:=if True then Add else Sub;Writeln(f(3));var g:=False ? f : default(integer->integer);Writeln(g=nil);Writeln((if False then Sub else Add)(5));end.","4\nTrue\n6\n");
    result("begin var k:=3; var f:integer->integer:=if True then (x->x+k) else (x->x-k); Inc(k); Writeln(f(2)); var values:=Arr(-2,0,3).Select(x->(if x<0 then -x else x)).ToArray; Writeln(values); end.","6\n[2,0,3]\n");
    result("const a=if True then 3 else 1 div 0; const b=False ? 1 div 0 : byte(7); begin var c:byte:=if True then 5 else 6; Writeln(a,' ',b,' ',c); end.","3 7 5\n");
    result("begin var &if:=True; Writeln(if &if then (1,2) else (3,4)); Writeln((True ? 'abc' : 'def')[2]); Writeln(False ? 1 : 2:4); end.","(1,2)\nb\n   2\n");
    result("begin var m:=MatrByRow(Seq(Seq(1,2),Seq(3))); Writeln(if m.RowCount=0 then 0 else m.Row(0).Length); var a:=Arr(1,2).ConvertAll(x->(x=1 ? 'first' : 'last')); Writeln(a); end.","2\n[first,last]\n");
    result("begin var x:=123bi; Writeln(x.ToString,' ',x.ToString()); Writeln((if False then x else 456bi).ToString); end.","123 123\n456\n");
    for (const auto& [branches,expected]:std::vector<std::pair<std::string,abc::Type>>{
        {"byte(1) else byte(2)",abc::Type::byte},{"byte(1) else shortint(2)",abc::Type::integer},
        {"word(1) else shortint(2)",abc::Type::integer},{"byte(1) else word(2)",abc::Type::word},
        {"1 else int64(2)",abc::Type::int64},{"1 else 2.5",abc::Type::real},
        {"'a' else 'abc'",abc::Type::string},{"longword(1) else shortint(2)",abc::Type::int64},
        {"1bi else 2",abc::Type::big_integer},{"nil else 'abc'",abc::Type::string}}) {
        const auto p=abc::compile("begin var x:=if True then "+branches+"; end.");require(p.locals[0].type==expected,"Conditional expression has a fixed source-compatible common type: "+branches);
    }
    for (const auto source:{
        "begin var x:=if 1 then 2 else 3; end.","begin var x:=True ? nil : nil; end.",
        "begin var x:=if True then 1 else 'abc'; end.","begin var x:=if True then Arr(1) else Arr(1.5); end.",
        "procedure P;begin end;begin var x:=True ? P() : P(); end.",
        "procedure P(var x:integer);begin end;begin var x:=1;var y:=2;P(if True then x else y);end."})compile_error(source,"E_TYPE");
    compile_error("begin var x:=if True then 1 else unknown; end.","E_NAME");
    compile_error("begin var x:=False ? 1 : nil; end.","E_UNSUPPORTED");
    compile_error("begin var x:=if True then 1; end.","E_SYNTAX");
    compile_error("begin var x:=True ? 1; end.","E_SYNTAX");
    runtime_error("begin Writeln(if False then 1 else 1 div 0); end.","E_DIV_ZERO");
    runtime_error("begin Writeln((if True then nil else Arr(1)).Length); end.","E_NIL");
    compile_error("begin Writeln('must never run'); var x:=if True then 1 else 'abc'; end.","E_TYPE");
    const auto good=abc::compile("begin var x:=if True then 1 else 2; Writeln(x); end.");
    auto bad=good;for(auto& op:bad.code)if(op.op==abc::Op::jump_false){op.operand=static_cast<std::size_t>(std::find_if(bad.code.begin(),bad.code.end(),[](const auto& item){return item.op==abc::Op::store || item.op==abc::Op::store_global;})-bad.code.begin());break;}
    error([&]{abc::verify(bad);},"E_BYTECODE");
    std::string deep="begin var x:=";for(int i=0;i<300;++i)deep+="if True then 1 else ";deep+="2;end.";compile_error(deep,"E_LIMIT");
}

void matrix_construction_library() {
    result("begin Writeln(Matr(2,3,1,2,3,4,5,6)); Writeln(PABCSystem.Matr(2,2,Arr(4,5,6,7))); Writeln(Matr(Arr(1,2),Arr(3))); Writeln(Matr(Arr(Arr(7),Arr(8,9)))); Writeln(Matr(Arr(1,2))); end.","[[1,2,3],[4,5,6]]\n[[4,5],[6,7]]\n[[1,2],[3,0]]\n[[7,0],[8,9]]\n[[1,2]]\n");
    result("begin var a:=Arr(Arr(1,2),Arr(3)); Writeln(MatrByRow(a)); Writeln(MatrByCol(a)); Writeln(MatrByRow(Seq(Arr(1,2),Arr(3)))); Writeln(PABCSystem.MatrByCol(Seq(Arr(1,2),Arr(3)))); end.","[[1,2],[3,0]]\n[[1,3],[2,0]]\n[[1,2],[3,0]]\n[[1,3],[2,0]]\n");
    result("begin Writeln(MatrByRow(Seq(Seq(1,2),Seq(3)))); Writeln(MatrByCol(Seq(Seq(1,2),Seq(3)))); Writeln(MatrByRow(2,3,Seq(1,2,3,4))); Writeln(MatrByCol(2,3,Seq(1,2,3,4))); Writeln(MatrByRow(1,2,'abc')); end.","[[1,2],[3,0]]\n[[1,3],[2,0]]\n[[1,2,3],[4,0,0]]\n[[1,3,0],[2,4,0]]\n[[a,b]]\n");
    result("begin var calls:=0; var s:=SeqGen(2,i->begin Inc(calls); Result:=Arr(i,i+1); end); Writeln(MatrByRow(s),' ',calls); end.","[[0,1],[1,2]] 8\n");
    result("begin var outer:=0; var inner:=0; var s:=SeqGen(2,i->begin Inc(outer); Result:=SeqGen(2,j->begin Inc(inner); Result:=i*10+j; end); end); Writeln(MatrByCol(s),' ',outer,' ',inner); end.","[[0,10],[1,11]] 5 6\n");
    result("begin var calls:=0; var s:=SeqGen(4,i->begin Inc(calls); Result:=i+1; end); Writeln(MatrByRow(1,2,s),' ',calls); calls:=0; Writeln(MatrByCol(0,3,s).Size,' ',calls); calls:=0; Writeln(MatrByRow(3,0,s).Size,' ',calls); end.","[[1,2]] 3\n(0,3) 1\n(3,0) 1\n");
    result("type A=array of integer; type S=sequence of integer; begin var a:=new A[0]; var s:=new S[0]; Writeln(MatrByRow(a).Size,' ',MatrByCol(a).Size); Writeln(MatrByRow(a.AsEnumerable).Size,' ',MatrByCol(s.AsEnumerable).Size); Writeln(Matr(new integer[0]).Size,' ',Matr(0,3,new integer[0]).Size); Writeln(MatrByRow(2147483647,0,Seq(1)).Size,' ',MatrByCol(0,2147483647,Seq(1)).Size); end.","(0,0) (0,0)\n(0,0) (0,0)\n(1,0) (0,3)\n(2147483647,0) (0,2147483647)\n");
    result("begin var m:=MatrByRow(Arr(Arr('abc'),new string[0])); Writeln(m[0,0],' ',m[1,0]=nil); var n:=MatrByCol(2,2,Seq('abc')); Writeln(n[0,0],' ',n[1,0]=nil,' ',n[0,1]=nil); end.","abc True\nabc True True\n");
    result("type R=record n:integer; s:string; a:array of integer; end; begin var r:R; r.n:=1; r.s:='abc'; r.a:=Arr(2); var m:=MatrByRow(Arr(Arr(r,r),new R[0])); r.n:=9; m[0,0].n:=7; m[0,0].a[0]:=8; Writeln(m[0,1].n,' ',r.a[0],' ',m[1,0].n,' ',m[1,0].s=nil,' ',m[1,0].a=nil); end.","1 8 0 True True\n");
    result("begin var a:=Arr(1); var m:=Matr(1,2,a,a); m[0,0][0]:=9; Writeln(a[0],' ',m[0,1][0]); end.","9 9\n");
    result("begin var l:=new List<integer>; l.Add(1); l.Add(2); l.Add(3); var s:=l.Select(x->begin if x=2 then l.Add(4); Result:=x; end); Writeln(MatrByRow(1,1,s),' ',l.Count); end.","[[1]] 4\n");
    result("type A=array of integer; begin var l:=new List<A>; l.Add(Arr(1,2)); l.Add(Arr(3)); Writeln(MatrByRow(l)); Writeln(MatrByCol(2,2,Arr(1,2,3))); end.","[[1,2],[3,0]]\n[[1,3],[2,0]]\n");
    for (int rows=0;rows<=4;++rows) for (int cols=0;cols<=4;++cols) for (bool column:{false,true}) {
        std::ostringstream expected;
        for (int r=0;r<rows;++r) for (int c=0;c<cols;++c) expected<<(column ? c*rows+r : r*cols+c)<<' ';
        const auto name=column ? "MatrByCol" : "MatrByRow";
        result("begin var m:="+std::string(name)+"("+std::to_string(rows)+","+std::to_string(cols)+",Range(0,30)); foreach var x in m.Elements do Write(x,' '); end.",expected.str());
    }
    for (const auto source:{
        "type A=array of integer; begin Matr(new A[0]); end."}) runtime_error(source,"E_EMPTY");
    for (const auto source:{
        "begin Matr(2,2,1,2,3); end.",
        "begin Matr(-1,1,new integer[0]); end.",
        "begin Matr(-1,-1,Arr(1)); end.",
        "begin MatrByRow(-1,2,Seq(1)); end.",
        "begin MatrByCol(2,-1,Seq(1)); end."}) runtime_error(source,"E_RANGE");
    runtime_error("begin Matr(50000,50000,new integer[0]); end.","E_OVERFLOW");
    runtime_error("begin var pass:=0; var s:=SeqGen(2,i->begin if i=0 then Inc(pass); Result:=Arr(i); end).Where(x->pass<>3); MatrByRow(s); end.","E_EMPTY");
    runtime_error("begin var pass:=0; var s:=SeqGen(2,i->begin if i=0 then Inc(pass); if pass=4 then Result:=Arr(i,i) else Result:=Arr(i); end); MatrByCol(s); end.","E_BOUNDS");
    result("begin var pass:=0; var s:=SeqGen(2,i->begin if i=0 then Inc(pass); Result:=Arr(i); end).Where(x->pass<>4); Writeln(MatrByRow(s),' ',pass); end.","[[0],[0]] 4\n");
    runtime_error("begin var a:array of integer:=nil; Matr(-1,0,a); end.","E_NIL");
    runtime_error("begin var s:sequence of integer:=nil; MatrByRow(-1,0,s); end.","E_RANGE");
    for (const auto source:{
        "type A=array of integer; begin var a:array of A:=nil; Matr(a); end.",
        "begin var a:array of integer:=nil; Matr(1,1,a); end.",
        "type A=array of integer; begin var a:array of A:=nil; MatrByRow(a); end.",
        "begin var a:array of integer:=nil; MatrByCol(Arr(Arr(1),a)); end.",
        "begin var a:array of integer:=nil; MatrByRow(Seq(a,a)); end.",
        "begin var s:sequence of integer:=nil; MatrByRow(2,2,s); end.",
        "begin var s:sequence of integer:=nil; MatrByCol(Seq(s)); end."}) runtime_error(source,"E_NIL");
    for (const auto source:{
        "begin MatrByRow(Seq(Seq(1),Seq(2,3))); end.",
        "begin MatrByCol(Seq(Seq(1),Seq(2,3))); end."}) runtime_error(source,"E_BOUNDS");
    runtime_error("begin var l:=new List<integer>; l.Add(1); var s:=l.Select(x->begin l.Add(2); Result:=x; end); MatrByRow(1,1,s); end.","E_MODIFIED");
    for (const auto source:{
        "begin Matr(); end.","begin Matr(1,1); end.","begin Matr(Arr(1),Arr('abc')); end.","begin MatrByRow(Seq(1)); end.","begin MatrByCol(Seq(Arr(1))); end.","begin MatrByCol(1,2,3); end.","begin MatrByRow(Arr(1)); end.","begin MatrByRow(1,2); end.","begin MatrByCol(new integer[1,1]); end."}) compile_error(source,"E_TYPE");
    {
        const auto p=abc::compile("function D(c:char;x:integer):integer; begin Write(c); Result:=x; end; function Data:array of integer; begin Write('C'); Result:=Arr(1); end; begin Matr(D('A',2),D('B',2),Data()); end.");std::istringstream in;std::ostringstream out;
        try { abc::execute(p,in,out);require(false,"Expected matrix initializer error"); }
        catch (const abc::Error& e) {require(e.code=="E_RANGE" && std::string_view(e.what())=="Initializer count must match the matrix element count" && e.russian=="Число начальных значений должно совпадать с числом элементов матрицы","Matr initializer mismatch has exact bilingual diagnostics");}
        require(out.str()=="ABC","Matr evaluates dimensions and params before checking initializer length");
    }
    abc::ExecutionOptions options;options.allocation_limit=30;
    error([&]{(void)run("begin MatrByRow(20,20,Seq(1)); end.","",options);},"E_LIMIT");
    options={};options.cancelled=[] {return true;};
    error([&]{(void)run("begin MatrByRow(Arr&<array of integer>(Arr(1))); end.","",options);},"E_CANCELLED");
    for (const auto source:{"begin Matr(1,1,1); end.","begin Matr(Arr(1)); end.","begin MatrByRow(Arr&<array of integer>(Arr(1))); end.","begin MatrByCol(Seq(Arr(1),Arr(2))); end.","begin MatrByRow(Seq(Seq(1))); end.","begin MatrByCol(1,1,Seq(1)); end."}) {
        const auto good=abc::compile(source);
        for (int kind=0;kind<4;++kind) {
            auto bad=good;for (auto& op:bad.code) if (op.op==abc::Op::matrix_build) {
                if (kind==0) op.operand=std::numeric_limits<std::size_t>::max();
                if (kind==1) op.operand=(op.operand&~std::size_t{15})|15;
                if (kind==2) op.operand&=15U;
                if (kind==3) op.type=abc::Type::integer;
            }
            error([&]{abc::verify(bad);},"E_BYTECODE");
        }
    }
}

void matrix_slices_library() {
    result("begin var m:=MatrGen(3,4,(r,c)->r*10+c); Writeln(m.MatrSlice(Arr(2,0,2),Arr(3,1))); Writeln(MatrSlice(m,1,2,1,3)); Writeln(PABCSystem.MatrSlice(m,Arr(1),Arr(0,2))); end.","[[23,21],[3,1],[23,21]]\n[[11,12,13],[21,22,23]]\n[[10,12]]\n");
    result("begin var m:=MatrGen(3,4,(r,c)->r*10+c); var a:=m.MatrSlice(1,0,0,3); var b:=m.MatrSlice(0,2,2,1); Writeln(a.Size,' ',b.Size); Writeln(m.MatrSlice(Arr(1,2),new integer[0]).Size); Writeln(m.MatrSlice(new integer[0],Arr(1,2,3)).Size); end.","(0,4) (3,0)\n(2,0)\n(0,3)\n");
    result("begin var m:array[,] of integer:=nil; var z:=new integer[0]; var s:=m.MatrSlice(z,z); Writeln(s=nil,' ',s.Size); end.","False (0,0)\n");
    result("begin var a:=new integer[2147483647,0]; var b:=new integer[0,2147483647]; Writeln(a.MatrSlice(Arr(2147483646),new integer[0]).Size); Writeln(b.MatrSlice(new integer[0],Arr(2147483646)).Size); end.","(1,0)\n(0,1)\n");
    result("type R=record x:integer; a:array of integer; end; begin var r:R; r.x:=1; r.a:=Arr(2); var m:=MatrFill(1,1,r); var s:=m.MatrSlice(Arr(0,0),Arr(0)); s[0,0].x:=9; s[0,0].a[0]:=7; Writeln(m[0,0].x,' ',s[1,0].x,' ',m[0,0].a[0]); end.","1 1 7\n");
    result("begin var m:=MatrFill(1,1,Arr(3)); var s:=m.MatrSlice(0,0,0,0); s[0,0][0]:=8; Writeln(m[0,0][0],' ',s=m); var text:=MatrFill(1,1,'abc'); Writeln(text.MatrSlice(Arr(0),Arr(0))); var empty:=new string[0,0]; Writeln(empty.MatrSlice(new integer[0],new integer[0]).Size); end.","8 False\n[[abc]]\n(0,0)\n");
    for (int rows=1;rows<=4;++rows) for (int cols=1;cols<=4;++cols) {
        const auto head="begin var m:=MatrGen("+std::to_string(rows)+","+std::to_string(cols)+",(r,c)->r*10+c); ";
        std::ostringstream expected;
        for (int r=rows-1;r>=0;--r) for (int c=cols-1;c>=0;--c) expected<<r*10+c<<' ';
        result(head+"var r:=Range("+std::to_string(rows-1)+",0,-1).ToArray; var c:=Range("+std::to_string(cols-1)+",0,-1).ToArray; var s:=m.MatrSlice(r,c); foreach var x in s.Elements do Write(x,' '); end.",expected.str());
        expected.str(""); expected.clear();
        for (int r=0;r<rows;++r) for (int c=0;c<cols;++c) expected<<r*10+c<<' ';
        result(head+"foreach var x in m.MatrSlice(0,"+std::to_string(rows-1)+",0,"+std::to_string(cols-1)+").Elements do Write(x,' '); end.",expected.str());
    }
    for (const auto source:{
        "begin var m:=new integer[2,2]; m.MatrSlice(Arr(-1),Arr(0)); end.",
        "begin var m:=new integer[2,2]; m.MatrSlice(Arr(0),Arr(2)); end.",
        "begin var m:=new integer[0,0]; m.MatrSlice(Arr(0),new integer[0]); end.",
        "begin var m:=new integer[0,0]; m.MatrSlice(new integer[0],Arr(0)); end.",
        "begin var m:=new integer[3,3]; m.MatrSlice(2,0,0,2); end.",
        "begin var m:=new integer[3,3]; m.MatrSlice(0,2,2,0); end."}) runtime_error(source,"E_RANGE");
    for (const auto source:{
        "begin var m:array[,] of integer:=nil; m.MatrSlice(Arr(-1),Arr(0)); end.",
        "begin var m:array[,] of integer:=nil; m.MatrSlice(new integer[0],Arr(-1)); end.",
        "begin var m:=new integer[1,1]; m.MatrSlice(nil,Arr(0)); end.",
        "begin var m:=new integer[1,1]; m.MatrSlice(Arr(-1),nil); end.",
        "begin var m:array[,] of integer:=nil; m.MatrSlice(-1,-1,-1,-1); end."}) runtime_error(source,"E_NIL");
    for (const auto source:{
        "begin MatrSlice(Arr(1),Arr(0),Arr(0)); end.",
        "begin var m:=new integer[1,1]; m.MatrSlice(Arr(0.0),Arr(0)); end.",
        "begin var m:=new integer[1,1]; m.MatrSlice(Seq(0),Arr(0)); end.",
        "begin var m:=new integer[1,1]; m.MatrSlice(Arr(0),0); end.",
        "begin var m:=new integer[1,1]; m.MatrSlice(0,0); end.",
        "begin var m:=new integer[1,1]; m.MatrSlice(0,0,0); end.",
        "begin var m:=new integer[1,1]; m.MatrSlice; end."}) compile_error(source,"E_TYPE");
    const std::array<std::string_view,4> bounds{"-1,2,-1,2","0,2,-1,2","0,0,-1,2","0,0,0,2"};
    const std::array<std::string_view,4> english{"Starting row index is outside matrix bounds","Ending row index is outside matrix bounds","Starting column index is outside matrix bounds","Ending column index is outside matrix bounds"};
    const std::array<std::string_view,4> russian{"Начальный индекс строки находится за границами матрицы","Конечный индекс строки находится за границами матрицы","Начальный индекс столбца находится за границами матрицы","Конечный индекс столбца находится за границами матрицы"};
    for (std::size_t i=0;i<bounds.size();++i) {
        try { (void)run("begin\n var m:=new integer[1,1]; m.MatrSlice("+std::string(bounds[i])+");\nend."); require(false,"Expected a slice bounds error"); }
        catch (const abc::Error& e) { require(e.code=="E_RANGE" && e.location.line==2 && std::string_view(e.what())==english[i] && e.russian==russian[i],"MatrSlice preserves distinct bilingual bound errors and row-before-column order"); }
    }
    {
        const auto p=abc::compile("function B(c:char; x:integer):integer; begin Write(c); Result:=x; end; begin var m:=new integer[1,1]; m.MatrSlice(B('A',-1),B('B',2),B('C',-1),B('D',2)); end.");
        std::istringstream in;std::ostringstream out;
        error([&]{abc::execute(p,in,out);},"E_RANGE"); require(out.str()=="ABCD","MatrSlice evaluates every bound before validating them");
    }
    abc::ExecutionOptions options;options.allocation_limit=30;
    error([&]{(void)run("begin var m:=new integer[2,2]; m.MatrSlice(Arr(0,1,0,1,0,1),Arr(0,1,0,1,0,1)); end.","",options);},"E_LIMIT");
    options={};options.cancelled=[] {return true;};
    error([&]{(void)run("begin var m:=new integer[1,1]; m.MatrSlice(Arr(0),Arr(0)); end.","",options);},"E_CANCELLED");
    for (const auto source:{"begin var m:=new integer[2,2]; m.MatrSlice(Arr(0),Arr(1)); end.","begin var m:=new integer[2,2]; m.MatrSlice(0,1,0,1); end."}) {
        const auto good=abc::compile(source);
        for (int kind=0;kind<4;++kind) {
            auto bad=good;
            for (auto& op:bad.code) if (op.op==abc::Op::matrix_operation) {
                if (kind==0) op.operand=std::numeric_limits<std::size_t>::max();
                if (kind==1) op.operand=(op.operand&~std::size_t{15})|15;
                if (kind==2) op.operand&=65535U;
                if (kind==3) op.type=abc::Type::integer;
            }
            error([&]{abc::verify(bad);},"E_BYTECODE");
        }
        abc::Values values{good,1000};
        const auto it=std::find_if(good.code.begin(),good.code.end(),[](const auto& op){return op.op==abc::Op::matrix_operation;});
        const auto type=it->type,array=static_cast<abc::Type>((it->operand&65535U)>>4); const auto method=static_cast<abc::MatrixMethod>(it->operand&15U);
        auto m=values.matrix(type,2,2);std::vector<abc::Value> args;
        if (method==abc::MatrixMethod::slice_indices) { auto a=values.array(array,2);values.write(a->items[1],std::int32_t{1});args={a,a}; }
        else args={std::int32_t{0},std::int32_t{1},std::int32_t{0},std::int32_t{1}};
        options={};options.instruction_limit=1;
        error([&]{(void)abc::matrix_operation(values,type,array,m,method,args,options);},"E_LIMIT");
    }
}

void collection_callbacks_library() {
    result("begin var a:=Arr(1,2,3); Writeln(a.Transform(x->x*2),' ',a); Writeln(a.Transform((x,i)->x+i)); a.Fill(7); Writeln(a); a.Fill(i->i*3); Writeln(a); var b:array of string:=a.ConvertAll((x,i)->IntToStr(x+i)); Writeln(b); end.","[2,4,6] [2,4,6]\n[2,5,8]\n[7,7,7]\n[0,3,6]\n[0,4,8]\n");
    result("begin var m:=MatrFill(2,2,0); m.Fill((r,c)->r*10+c); m.Transform((x,r,c)->x+r+c); Writeln(m); var a:array[,] of string:=m.ConvertAll(x->IntToStr(x)); Writeln(a,' ',a.Size); var b:=m.ConvertAll((x,r,c)->x+r+c); Writeln(b); end.","[[0,2],[11,13]]\n[[0,2],[11,13]] (2,2)\n[[0,3],[12,15]]\n");
    result("begin var l:=new List<integer>; l.Add(2); l.Add(3); Writeln(l.Transform(x->x*2)=l,' ',l); Writeln(l.Transform((x,i)->x+i)); Writeln(l.Fill(7)=l,' ',l); Writeln(l.Fill(i->i+10)); var text:List<string>:=l.ConvertAll(x->IntToStr(x)); Writeln(text); end.","True [4,6]\n[4,7]\nTrue [7,7]\n[10,11]\n[10,11]\n");
    result("function Twice(x:integer):integer; begin Result:=x*2; end; procedure PrintValue(x:integer); begin Write(x,' '); end; begin var a:=Arr(1,2); Transform(a,Twice); Writeln(ConvertAll(a,Twice)); Fill(a,Twice); Writeln(a); PABCSystem.ForEach(a,PrintValue); &ForEach(Seq(3,4),PrintValue); end.","[4,8]\n[0,2]\n0 2 3 4 ");
    result("begin var sum:=0; Arr(1,2,3).ForEach(x->sum:=sum+x); Seq(1,2).ForEach((x,i)->sum:=sum+x+i); 'ab'.ForEach((c,i)->sum:=sum+Ord(c)+i); Writeln(sum); var m:=MatrGen(2,2,(r,c)->r+c); m.ForEach((x,r,c)->sum:=sum+x+r+c); Writeln(sum); end.","206\n214\n");
    result("begin var l:=new List<integer>; l.Add(1); l.Add(2); var total:=0; l.ForEach((x,i)->total:=total+x+i); Writeln(total); end.","4\n");
    result("begin Writeln(10+Seq(1,2).Select(x->begin Arr(0).ForEach(y->Write('x')); Result:=x*2; end).Sum*3); Writeln(7); end.","xx28\n7\n");
    result("begin Seq(1,2).ForEach(procedure(x:integer)->begin if x=1 then Exit; Write(x); end); Writeln('done'); end.","2done\n");
    result("begin var result:=Arr(0,0).ConvertAll(x->ReadInteger); Writeln(result); result.ForEach(x->Writeln(x)); end.","[5,7]\n5\n7\n","5 7");
    result("begin var m:=new integer[1,2]; var action:integer->():=x->Write(x,' '); var f:(integer,integer)->integer:=(r,c)->r+c+1; m.Fill(f); m.ForEach(action); Writeln; var g:integer->integer:=x->x+10; m.Transform(g); Writeln(m); end.","1 2 \n[[11,12]]\n");
    result("type R=record f:integer->integer; end; function Make(k:integer):integer->integer; begin Result:=x->x+k; end; begin var r:R; r.f:=Make(2); var fs:=Arr(r.f); var l:=new List<integer->integer>; l.Add(Make(3)); Writeln(Arr(1).Transform(r.f),' ',Arr(1).ConvertAll(fs[0]),' ',Arr(1).Transform(l[0]),' ',Arr(1).ConvertAll(Make(5))); end.","[3] [3] [4] [6]\n");
    result("function Make(k:integer):integer->(); begin Result:=x->Write(x+k,' '); end; begin var a:=(x:integer)->Write(x,' '); Seq(1).ForEach(a); Seq(2).ForEach(Make(10)); var actions:=Arr(Make(20)); Seq(3).ForEach(actions[0]); end.","1 12 23 ");
    result("begin var f:integer->integer; f:=x->begin f:=x->99; Result:=x+1; end; Writeln(Arr(1,2).Transform(f)); end.","[2,3]\n");
    result("begin var m:=new integer[1,3]; m.Transform((x,r,c)->begin m[0,2]:=9; Result:=x+1; end); Writeln(m); end.","[[1,1,10]]\n");
    result("begin var a:=Arr(1,2); var alias:=a; a.Transform(x->begin SetLength(a,1); Result:=x+1; end); Writeln(alias,' ',a); end.","[2,3] [1]\n");
    result("begin var l:=new List<integer>; l.Add(1); l.Add(2); l.Transform(x->begin l.Add(9); Result:=x+1; end); Writeln(l); end.","[2,3,9,9]\n");
    result("begin var l:=new List<integer>; l.Add(1); l.Add(2); l.Fill(i->begin l.Add(9); Result:=i; end); Writeln(l); end.","[0,1,9,9]\n");
    runtime_error("begin var l:=new List<integer>; l.Add(1); l.Transform(x->begin l.Clear; Result:=x; end); end.","E_BOUNDS");
    runtime_error("begin var l:=new List<integer>; l.Add(1); l.Fill(i->begin l.Clear; Result:=i; end); end.","E_BOUNDS");
    result("begin var l:=new List<integer>; l.Add(1); l.Add(2); l.Add(3); var converted:=l.ConvertAll(x->begin if l.Count=3 then l.RemoveAt(2); Result:=x*2; end); Writeln(l,' ',converted); end.","[1,2] [2,4]\n");
    result("begin var l:=new List<integer>; l.Add(1); l.Add(2); var converted:=l.ConvertAll(x->begin l.Clear; Result:=x; end); Writeln(l.Count,' ',converted.Count); end.","0 0\n");
    result("begin var a:=Arr(1,2); a.ForEach(x->begin Write(x); a[1]:=9; end); end.","19");
    for (const auto source:{
        "begin var l:=new List<integer>; l.Add(1); l.ForEach(x->l.Add(2)); end.",
        "begin var l:=new List<integer>; l.Add(1); l.ForEach((x,i)->l[0]:=x); end.",
        "begin var l:=new List<integer>; l.Add(1); foreach var x in l do l.Fill(1); end."}) runtime_error(source,"E_MODIFIED");
    result("type R=record n:integer; a:array of integer; end; begin var r:R; r.n:=2; r.a:=Arr(1); var a:=Arr(r,r); a.Fill(r); a[0].n:=9; a[0].a[0]:=7; Writeln(a[1].n,' ',r.a[0]); a.ForEach(x->x.n:=99); Writeln(a[0].n,' ',a[1].n); a.Transform(x->begin Inc(x.n); Result:=x; end); Writeln(a[0].n,' ',a[1].n); end.","2 7\n9 2\n10 3\n");
    result("type R=record n:integer; end; begin var l:=new List<R>; var r:R; r.n:=2; l.Add(r); var a:=l.ConvertAll(x->x); a[0].n:=7; Writeln(l[0].n,' ',a[0].n); end.","2 7\n");
    result("type F=integer->integer; begin var a:=new F[2]; a.Fill(x->x+1); Writeln(a[0](2),' ',a[1](4),' ',a[0]=a[1]); a.Fill(i->(x:integer)->x+i); Writeln(a[0](10),' ',a[1](10)); end.","3 5 True\n10 11\n");
    result("begin var f:integer->integer; var a:=new integer[0]; a.Fill(f); Writeln(a.Length); var l:=new List<integer>; Writeln(l.Transform(f)=l); var s:string:=nil; var strings:=new string[2]; strings.Fill(s); Writeln(strings[0]=nil,' ',strings[1]=nil); end.","0\nTrue\nTrue True\n");
    result("begin var a:=new integer[0]; a.Fill(nil); Writeln(a.Length); var m:=new integer[0,2]; m.Fill((r,c)->r+c); m.Transform(x->x); Writeln(m.ConvertAll(x->IntToStr(x)).Size); var l:=new List<integer>; Writeln(l.ConvertAll(x->IntToStr(x)).Count); end.","0\n(0,2)\n0\n");
    for (const auto source:{
        "begin var f:integer->integer; Writeln(new integer[0].Transform(f)); end.",
        "begin var f:integer->integer; Writeln(new integer[0].ConvertAll(f)); end.",
        "begin var l:=new List<integer>; var f:integer->integer; l.Fill(f); end.",
        "begin var m:=new integer[0,2]; var f:(integer,integer)->integer; m.Fill(f); end.",
        "begin var m:=new integer[2,0]; var f:integer->integer; m.Transform(f); end.",
        "begin var m:=new integer[0,2]; var p:integer->(); m.ForEach(p); end.",
        "begin var p:integer->(); SeqFill(0,1).ForEach(p); end.",
        "begin var a:array of integer; a.Fill(1); end.",
        "begin var f:integer->integer; Arr(1).Fill(f); end.",
        "begin var l:List<integer>; l.Transform(x->x); end."}) runtime_error(source,"E_NIL");
    for (const auto source:{
        "begin Arr(1).Transform((x:real)->x); end.",
        "begin Arr(1).Transform(x->x*1.5); end.",
        "begin var m:=new integer[1,1]; m.Fill(x->x); end.",
        "begin var m:=new integer[1,1]; m.Fill(7); end.",
        "begin Arr(1).Fill((i:real)->1); end.",
        "begin Arr(1).ConvertAll(x->Print(x)); end.",
        "begin Seq(1).ForEach(x->x+1); end.",
        "begin Arr(1).ForEach((var x:integer)->Inc(x)); end.",
        "begin Writeln(Seq(1).ForEach(x->Print(x))); end.",
        "begin var l:=new List<integer>; l.ConvertAll((x,i)->x+i); end.",
        "begin var l:=new List<integer>; ConvertAll(l,x->x); end."}) compile_error(source,"E_TYPE");
    const auto failed=[&](std::string_view text,std::string_view code,std::string_view expected) {
        const auto p=abc::compile(text);std::istringstream in;std::ostringstream out;
        error([&]{abc::execute(p,in,out);},code,text);require(out.str()==expected,"Collection operation preserves callback and failure order");
    };
    failed("begin var l:=new List<integer>; l.Add(1); l.ConvertAll(x->begin Write(x); l.Add(2); Result:=x; end); end.","E_BOUNDS","12");
    failed("begin Seq(1,2).ForEach(x->begin Write(x); if x=2 then Assert(False); end); end.","E_ASSERT","12");
    abc::ExecutionOptions options;options.instruction_limit=100;
    error([&]{(void)run("begin Seq(1).ForEach(x->begin while True do continue; end); end.","",options);},"E_LIMIT");
    options={};options.call_limit=4;
    error([&]{(void)run("begin var p:integer->(); p:=x->Seq(x).ForEach(p); Seq(1).ForEach(p); end.","",options);},"E_LIMIT");
    options={};options.cancelled=[] { return true; };
    error([&]{(void)run("begin Seq(1).ForEach(x->Print(x)); end.","",options);},"E_CANCELLED");
    for (const auto text:{"begin Arr(1).Transform(x->x+1); end.","begin var a:=Arr(1); a.Fill(2); end.","begin Seq(1).ForEach(x->Print(x)); end.","begin var l:=new List<integer>; l.ConvertAll(x->x); end."}) {
        const auto good=abc::compile(text);
        for (const auto operand:{std::size_t{0},std::numeric_limits<std::size_t>::max()}) {
            auto bad=good;for (auto& op:bad.code) if (op.op==abc::Op::collection_operation) op.operand=operand;
            error([&]{abc::verify(bad);},"E_BYTECODE");
        }
    }
}
void escaped_identifiers_language() {
    result("begin var &begin:=2; var &end:=3; var &true:=9; var &not:=4; Writeln(&begin+&end,' ',&true,' ',true,' ',&not); end.","5 9 True 4\n");
    result("type &array=integer; &record=integer; &tuple=integer; begin var a:=new &array[2]; a[0]:=7; var f:&record->&tuple:=x->x+1; Writeln(a[0],' ',f(3)); end.","7 4\n");
    result("type &empty_result=integer; begin var f:()->&empty_result:=()->7; Writeln(f()); end.","7\n");
    result("type R=record &end:integer; &foreach:integer->integer; end; begin var r:R; r.&end:=3; r.ForEach:=x->x+2; Writeln(r.&end,' ',r.ForEach(4)); end.","3 6\n");
    result("procedure &ForEach(x:integer); begin Write(x); end; begin &ForEach(7); PABCSystem.ForEach(Seq(1),x->Write(x)); end.","71");
    result("begin var &Я:=3; var &or:=5; Writeln(&я,' ',&or and 3); end.","3 1\n");
    compile_error("begin var a:&array; end.","E_UNSUPPORTED");
    compile_error("begin var a:&record; end.","E_UNSUPPORTED");
    compile_error("type &record=integer; begin var a:record end; a:=1; end.","E_TYPE");
    compile_error("begin var &1:=1; end.","E_SYNTAX");
    compile_error("begin 1; end.","E_TYPE");
    result("begin new integer[0].ForEach(x->Print(x)); (Seq(1)).ForEach(x->Write(x)); end.","1");
    try { (void)abc::compile("begin Writeln(&Я); end.");require(false,"Expected an unknown escaped identifier"); }
    catch (const abc::Error& caught) { require(caught.code=="E_NAME" && caught.location.column==15 && !caught.russian.empty(),"Escaped identifiers retain the source column of the ampersand and bilingual diagnostics"); }
}

void array_operations_library() {
    result("begin Writeln(ArrFill(3,7),' ',MatrFill(2,2,9)); Writeln(PABCSystem.ArrFill(2,'Я'),' ',PABCSystem.MatrFill(1,2,'ab')); end.","[7,7,7] [[9,9],[9,9]]\n[Я,Я] [[ab,ab]]\n");
    result("begin var m:=MatrGen(2,3,(r,c)->r*10+c); Writeln(m.Size,' ',m.Size(),' ',Size(m),' ',PABCSystem.Size(m)); Writeln(Transpose(m)); Writeln(m.Elements.ToArray,' ',Elements(m).ToArray,' ',PABCSystem.Elements(m).ToArray); end.","(2,3) (2,3) (2,3) (2,3)\n[[0,10],[1,11],[2,12]]\n[0,1,2,10,11,12] [0,1,2,10,11,12] [0,1,2,10,11,12]\n");
    result("begin Writeln(ArrFill(0,1),' ',MatrFill(0,3,1).Size,' ',MatrFill(3,0,1).Size); Writeln(Transpose(MatrFill(0,3,1)).Size,' ',Transpose(MatrFill(3,0,1)).Size); Writeln(MatrEqual(new integer[0,3],new integer[0,4]),' ',MatrEqual(new integer[0,3],new integer[3,0])); end.","[] (0,3) (3,0)\n(3,0) (0,3)\nFalse False\n");
    result("begin Writeln(MatrFill(2147483647,0,1).Size,' ',Transpose(MatrFill(0,2147483647,1)).Size); end.","(2147483647,0) (2147483647,0)\n");
    result("type R=record n:integer; a:array of integer; end; begin var r:R; r.n:=3; r.a:=Arr(1); var a:=ArrFill(2,r); var m:=MatrFill(1,2,r); r.n:=99; a[0].n:=7; m[0,0].n:=8; a[0].a[0]:=9; Writeln(a[1].n,' ',m[0,1].n,' ',r.n,' ',m[0,1].a[0]); end.","3 3 99 9\n");
    result("type A=array of integer; begin var a:=Arr(1); var rows:=ArrFill(2,a); var m:=MatrFill(1,2,a); rows[0][0]:=7; Writeln(rows[1][0],' ',m[0,0][0],' ',a[0]); end.","7 7 7\n");
    result("type R=record n:integer; a:array of integer; end; begin var m:=new R[1,2]; m[0,0].n:=1; m[0,0].a:=Arr(2); var t:=Transpose(m); t[0,0].n:=9; t[0,0].a[0]:=7; Writeln(m[0,0].n,' ',m[0,0].a[0],' ',t.Size,' ',m.Size); end.","1 7 (2,1) (1,2)\n");
    result("begin var m:=MatrFill(1,2,1bi shl 80); Writeln(m.Size,' ',m[0,1]=1bi shl 80); Writeln(ArrFill(2,not(MaxInt))); var s:string:=nil; Writeln(ArrEqual(ArrFill(2,s),ArrFill(2,s)),' ',ArrEqual(ArrFill(2,s),ArrFill(2,''))); end.","(1,2) True\n[-2147483648,-2147483648]\nTrue False\n");
    result("begin Writeln(ArrEqual(Arr(1,2),Arr(1,2)),' ',Arr(1,2).ArrEqual(Arr(1,3)),' ',ArrEqual(Arr(1),Arr(1,2))); Writeln(PABCSystem.ArrEqual(Arr(True,False),Arr(True,False))); var m:=MatrGen(2,2,(r,c)->r+c); Writeln(MatrEqual(m,m.Copy),' ',m.MatrEqual(m.Copy),' ',m=m.Copy); end.","True False False\nTrue\nTrue True False\n");
    result("begin var a:array of integer; var b:array of integer; var m:array[,] of integer; var n:array[,] of integer; Writeln(ArrEqual(a,b),' ',MatrEqual(m,n)); Writeln(ArrEqual(nil,Arr(1)),' ',ArrEqual(Arr(1),nil)); Writeln(MatrEqual(nil,new integer[0,0]),' ',MatrEqual(new integer[0,0],nil)); end.","True True\nFalse False\nFalse False\n");
    result("type A=array of integer; begin var x:=Arr(1); var a:=new A[1]; var b:=new A[1]; a[0]:=x; b[0]:=Arr(1); Writeln(ArrEqual(a,b)); b[0]:=x; Writeln(ArrEqual(a,b)); var m:=MatrFill(1,1,x); var n:=MatrFill(1,1,Arr(1)); Writeln(MatrEqual(m,n)); n[0,0]:=x; Writeln(MatrEqual(m,n)); end.","False\nTrue\nFalse\nTrue\n");
    result("type R=record n:integer; end; begin var a:=new R[1]; var b:=new R[1]; a[0].n:=2; b[0].n:=2; Writeln(ArrEqual(a,b)); b[0].n:=3; Writeln(ArrEqual(a,b)); var m:=new R[1,1]; var n:=new R[1,1]; m[0,0].n:=2; n[0,0].n:=2; Writeln(MatrEqual(m,n)); end.","True\nFalse\nTrue\n");
    result("begin var f:integer->integer:=x->x+1; Writeln(ArrEqual(ArrFill(2,f),ArrFill(2,f))); var g:integer->integer:=x->x+1; Writeln(ArrEqual(ArrFill(1,f),ArrFill(1,g))); end.","True\nFalse\n");
    result("function Size(n:integer):integer; begin Result:=n+1; end; begin Writeln(Size(2),' ',PABCSystem.Size(new integer[1,2])); end.","3 (1,2)\n");
    for (int rows=0;rows<=4;++rows) for (int cols=0;cols<=4;++cols) {
        std::string expected="("+std::to_string(cols)+","+std::to_string(rows)+") [";bool comma=false;
        for (int c=0;c<cols;++c) for (int r=0;r<rows;++r) { if (comma) expected+=",";comma=true;expected+=std::to_string(r*10+c); }
        expected+="]\nTrue\n";
        result("begin var m:=MatrGen("+std::to_string(rows)+","+std::to_string(cols)+",(r,c)->r*10+c); var t:=Transpose(m); Writeln(t.Size,' ',t.Elements.ToArray); Writeln(MatrEqual(m,Transpose(t))); end.",expected);
    }
    for (const auto source:{
        "begin ArrFill(-1,1); end.","begin MatrFill(-1,0,1); end.","begin MatrFill(0,-1,1); end."}) runtime_error(source,"E_RANGE");
    for (const auto source:{
        "begin var m:array[,] of integer; Writeln(m.Size); end.","begin var m:array[,] of integer; Writeln(Transpose(m)); end.",
        "begin var m:array[,] of integer; Writeln(m.Elements.Count); end."}) runtime_error(source,"E_NIL");
    for (const auto source:{
        "begin ArrFill(1); end.","begin MatrFill(1,2,3,4); end.","begin ArrFill(1,nil); end.",
        "procedure P; begin end; begin ArrFill(1,P()); end.","begin Transpose(Arr(1)); end.",
        "begin Size(Arr(1)); end.","begin ArrEqual(Arr(1),Arr(1.5)); end.",
        "begin MatrEqual(new integer[1,1],new real[1,1]); end.",
        "begin ArrEqual(new integer[1,1],new integer[1,1]); end.","begin MatrEqual(Arr(1),Arr(1)); end.",
        "begin ArrEqual(nil,nil); end."}) compile_error(source,"E_TYPE");
    const auto failed=[&](std::string_view text,std::string_view output) {
        const auto p=abc::compile(text); std::istringstream in; std::ostringstream out;
        error([&]{abc::execute(p,in,out);},"E_RANGE",text); require(out.str()==output,"Array fill evaluates every argument before dimension validation");
    };
    failed("function X:integer; begin Write('X'); Result:=7; end; begin ArrFill(-1,X()); end.","X");
    failed("function R:integer; begin Write('R'); Result:=-1; end; function C:integer; begin Write('C'); Result:=-1; end; function X:integer; begin Write('X'); Result:=7; end; begin MatrFill(R(),C(),X()); end.","RCX");
    abc::ExecutionOptions options; options.allocation_limit=30;
    error([&]{(void)run("begin ArrFill(100,1); end.","",options);},"E_LIMIT");
    error([&]{(void)run("begin MatrFill(10,10,1); end.","",options);},"E_LIMIT");
    options={};options.cancelled=[] { return true; };
    error([&]{(void)run("begin ArrFill(10,1); end.","",options);},"E_CANCELLED");
    const auto p=abc::compile("begin var a:=ArrFill(3,1); var m:=MatrFill(1,3,1); ArrEqual(a,a); MatrEqual(m,m); end.");
    const auto array_op=std::find_if(p.code.begin(),p.code.end(),[](const auto& op){return op.op==abc::Op::array_operation && (op.operand&255U)==static_cast<std::size_t>(abc::ArrayOperation::equal_array);});
    const auto matrix_op=std::find_if(p.code.begin(),p.code.end(),[](const auto& op){return op.op==abc::Op::array_operation && (op.operand&255U)==static_cast<std::size_t>(abc::ArrayOperation::equal_matrix);});
    abc::Values values{p,1000};auto array=values.array(array_op->type,3),matrix=values.matrix(matrix_op->type,1,3);
    const std::array<abc::Value,2> arrays{array,array},matrices{matrix,matrix};
    options={};options.instruction_limit=1;
    error([&]{(void)abc::array_operation(values,array_op->type,abc::Type::boolean,abc::ArrayOperation::equal_array,arrays,options);},"E_LIMIT");
    options.instruction_limit=0;
    require(std::get<bool>(abc::array_operation(values,matrix_op->type,abc::Type::boolean,abc::ArrayOperation::equal_matrix,matrices,options)),"MatrEqual preserves the source identity shortcut while ArrEqual still enumerates");
    for (const auto text:{"begin ArrFill(1,1); end.","begin MatrFill(1,1,1); end.","begin Size(new integer[1,1]); end.","begin Transpose(new integer[1,1]); end.","begin ArrEqual(Arr(1),Arr(2)); end."}) {
        const auto good=abc::compile(text);
        for (const auto operand:{std::size_t{0},std::numeric_limits<std::size_t>::max()}) {
            auto bad=good;for (auto& op:bad.code) if (op.op==abc::Op::array_operation) op.operand=operand;
            error([&]{abc::verify(bad);},"E_BYTECODE");
        }
    }
}

void matrix_lines_library() {
    result("begin var m:=MatrGen(2,3,(r,c)->r*10+c); Writeln(m.Row(1),' ',m.Col(2)); Writeln(m.Rows,' ',m.Cols); Writeln(m.RowSeq(1).ToArray,' ',m.ColSeq(2).ToArray); Writeln(m.RowsSeq.Select(x->x.ToArray).ToArray,' ',m.ColsSeq.Select(x->x.ToArray).ToArray); end.","[10,11,12] [2,12]\n[[0,1,2],[10,11,12]] [[0,10],[1,11],[2,12]]\n[10,11,12] [2,12]\n[[0,1,2],[10,11,12]] [[0,10],[1,11],[2,12]]\n");
    result("begin var m:=MatrGen(2,2,(r,c)->r*10+c); Writeln(Row(m,0),' ',PABCSystem.Col(m,1)); Writeln(Rows(m),' ',Cols(m)); Writeln(RowSeq(m,0).ToArray,' ',ColSeq(m,1).ToArray); Writeln(RowsSeq(m).Select(x->x.ToArray).ToArray,' ',ColsSeq(m).Select(x->x.ToArray).ToArray); end.","[0,1] [1,11]\n[[0,1],[10,11]] [[0,10],[1,11]]\n[0,1] [1,11]\n[[0,1],[10,11]] [[0,10],[1,11]]\n");
    result("begin var m:=MatrGen(2,3,(r,c)->r*10+c); m.SwapRows(0,1); Writeln(m); SwapCols(m,0,2); Writeln(m); PABCSystem.SwapRows(m,0,0); m.SwapCols(1,1); Writeln(m); end.","[[10,11,12],[0,1,2]]\n[[12,11,10],[2,1,0]]\n[[12,11,10],[2,1,0]]\n");
    result("begin var m:=new integer[2,3]; SetRow(m,0,Arr(1,2,3)); m.SetRow(1,Seq(4,5,6)); Writeln(m); SetCol(m,1,Arr(8,9)); m.SetCol(2,Seq(10,11)); Writeln(m); end.","[[1,2,3],[4,5,6]]\n[[1,8,10],[4,9,11]]\n");
    result("begin var m:=new char[1,2]; m.SetRow(0,'Яx'); Writeln(m.Row(0)); var l:=new List<char>; l.Add('a'); l.Add('b'); m.SetRow(0,l); Writeln(m); end.","[Я,x]\n[[a,b]]\n");
    result("begin var m:=MatrGen(2,2,(r,c)->r*10+c); var row:=m.Row(0); var col:=m.Col(0); var rows:=m.Rows; var cols:=m.Cols; row[0]:=7; col[0]:=8; rows[0][0]:=9; cols[0][0]:=6; Writeln(m,' ',rows[1],' ',rows[0]=rows[1]); end.","[[0,1],[10,11]] [10,11] False\n");
    result("begin var m:=new integer[1,2]; var row:=m.RowSeq(0); m[0,0]:=9; Writeln(row.ToArray,' ',row.ToArray); var seqs:=m.RowsSeq; var inner:=seqs.First; m[0,1]:=8; Writeln(inner.ToArray,' ',seqs.First.ToArray); end.","[9,0] [9,0]\n[9,8] [9,8]\n");
    result("begin var m:=MatrGen(2,2,(r,c)->r*10+c); var s:=m.RowSeq(0); foreach var x in s do foreach var y in s do Write(x,':',y,';'); Writeln; var outer:=m.RowsSeq; foreach var row in outer do foreach var other in outer.Take(1) do Write(row.ToArray,':',other.ToArray,';'); end.","0:0;0:1;1:0;1:1;\n[0,1]:[0,1];[10,11]:[0,1];");
    result("begin var m:=new integer[1,2]; var saved:=m.RowSeq(0); var rows:=m.RowsSeq; SetLength(m,1,1); m[0,0]:=9; Writeln(saved.ToArray,' ',rows.First.ToArray,' ',m); end.","[0,0] [0,0] [[9]]\n");
    result("begin var m:=new integer[2,3]; var alias:=m; m.SetRow(0,SeqGen(3,i->begin SetLength(m,1,1); Result:=i+1; end)); Writeln(alias,' ',m); end.","[[1,2,3],[0,0,0]] [[0]]\n");
    result("begin var m:=MatrGen(2,2,(r,c)->r*10+c); m.SetRow(0,m.RowSeq(1)); m.SetCol(1,m.ColSeq(0)); Writeln(m); end.","[[10,10],[10,10]]\n");
    result("begin var m:=MatrGen(2,2,(r,c)->r*10+c); var a:=Arr(7,8); m.SetRow(0,a); a[0]:=99; Writeln(m); end.","[[7,8],[10,11]]\n");
    result("begin var m:=new integer[3,0]; Writeln(m.Rows,' ',m.Cols); Writeln(m.RowsSeq.Select(x->x.ToArray).ToArray,' ',m.ColsSeq.Count); Writeln(m.Row(2),' ',m.RowSeq(2).Count); m.SetRow(2,new integer[0]); m.SwapRows(0,2); var n:=new integer[0,3]; Writeln(n.Rows,' ',n.Cols); Writeln(n.ColsSeq.Select(x->x.ToArray).ToArray,' ',n.RowsSeq.Count); Writeln(n.Col(2),' ',n.ColSeq(2).Count); n.SetCol(2,new integer[0]); n.SwapCols(0,2); end.","[[],[],[]] []\n[[],[],[]] 0\n[] 0\n[] [[],[],[]]\n[[],[],[]] 0\n[] 0\n");
    result("begin var m:=new integer[2147483647,0]; Writeln(m.RowsSeq.Take(1).First.Count,' ',m.RowSeq(2147483646).Count); var n:=new integer[0,2147483647]; Writeln(n.ColsSeq.Take(1).First.Count,' ',n.ColSeq(2147483646).Count); end.","0 0\n0 0\n");
    result("begin var m:array[,] of integer; Writeln(m.RowSeq(-1).Take(0).Count,' ',m.ColSeq(0).Take(0).Count,' ',m.RowsSeq.Take(0).Count,' ',m.ColsSeq.Take(0).Count); Writeln(new integer[0,0].RowSeq(0).Take(0).Count); end.","0 0 0 0\n0\n");
    result("type R=record n:integer; end; begin var m:=new R[2,1]; m[0,0].n:=1; m[1,0].n:=2; var a:=m.Row(0); a[0].n:=9; var b:=m.Col(0); b[0].n:=8; var t:=m.RowSeq(0).First; t.n:=7; Writeln(m[0,0].n,' ',m[1,0].n); var r:R; r.n:=5; m.SetRow(0,Arr(r)); r.n:=99; Writeln(m[0,0].n); end.","1 2\n5\n");
    result("type R=record n:integer; end; procedure Change(var n:integer;m:array[,] of R); begin m.SwapRows(0,1); Inc(n,10); end; begin var m:=new R[2,1]; m[0,0].n:=1; m[1,0].n:=2; Change(m[0,0].n,m); Writeln(m[0,0].n,' ',m[1,0].n); end.","12 1\n");
    result("type R=record n:integer; end; procedure Change(var n:integer;m:array[,] of R); begin var r:R; r.n:=8; m.SetRow(0,Arr(r)); Inc(n); end; begin var m:=new R[1,1]; Change(m[0,0].n,m); Writeln(m[0,0].n); end.","9\n");
    result("type A=array of integer; begin var m:=new A[1,1]; m[0,0]:=Arr(1); var row:=m.Row(0); row[0][0]:=9; Writeln(m[0,0][0]); var cols:=m.Cols; cols[0][0][0]:=8; Writeln(row[0][0]); end.","9\n8\n");
    result("var log:string; function M:array[,] of integer; begin log:=log+'M'; Result:=new integer[1,2]; end; function K:integer; begin log:=log+'K'; Result:=0; end; function S:sequence of integer; begin log:=log+'S'; Result:=SeqGen(2,i->begin log:=log+'C'; Result:=i; end); end; begin SetRow(M(),K(),S()); Writeln(log); end.","MKSCC\n");
    for (const auto source:{
        "begin var m:array[,] of integer; Writeln(m.Row(0)); end.",
        "begin var m:array[,] of integer; Writeln(m.Col(0)); end.",
        "begin var m:array[,] of integer; Writeln(m.Rows); end.",
        "begin var m:array[,] of integer; Writeln(m.Cols); end.",
        "begin var m:array[,] of integer; m.RowSeq(0).Any; end.",
        "begin var m:array[,] of integer; m.RowsSeq.Any; end.",
        "begin var m:array[,] of integer; m.SwapRows(0,-1); end.",
        "begin var m:array[,] of integer; var a:array of integer; m.SetRow(-1,a); end.",
        "begin var m:=new integer[1,1]; var a:array of integer; m.SetCol(0,a); end.",
        "begin var m:=new integer[1,1]; var a:sequence of integer; m.SetRow(-1,a); end."}) runtime_error(source,"E_NIL");
    for (const auto source:{
        "begin var m:array[,] of integer; m.Row(-1); end.",
        "begin var m:array[,] of integer; m.Col(-1); end.",
        "begin var m:array[,] of integer; m.RowSeq(-1).Any; end.",
        "begin var m:array[,] of integer; m.ColSeq(-1).Any; end.",
        "begin var m:array[,] of integer; m.SwapRows(-1,0); end.",
        "begin var m:array[,] of integer; m.SetRow(-1,Arr(1)); end.",
        "begin var m:=new integer[1,2]; m.Row(1); end.",
        "begin var m:=new integer[1,2]; m.Col(2); end.",
        "begin var m:=new integer[1,2]; m.SetRow(0,Arr(1)); end.",
        "begin var m:=new integer[1,2]; m.SetCol(0,Arr(1,2)); end.",
        "begin var m:=new integer[1,2]; m.SwapCols(0,2); end."}) runtime_error(source,"E_RANGE");
    runtime_error("begin var m:=new integer[1,2]; m.SetRow(-1,SeqGen(2,MaxInt,x->x+1)); end.","E_OVERFLOW");
    for (const auto source:{
        "begin Row(Arr(1),0); end.",
        "begin var m:=new integer[1,1]; m.Row(); end.",
        "begin var m:=new integer[1,1]; m.Rows(0); end.",
        "begin var m:=new integer[1,1]; m.SwapRows(0); end.",
        "begin var m:=new integer[1,1]; m.SetRow(0,Arr(1.5)); end.",
        "begin var m:=new integer[1,1]; m.SetCol(0,Seq(1.5)); end.",
        "begin var m:=new integer[1,1]; m.SetRow(0,new integer[1,1]); end."}) compile_error(source,"E_TYPE");
    for (const auto& [source,english,russian]:{
        std::array<std::string_view,3>{"begin\nvar m:=new integer[1,1]; m.Row(-1);\nend.","Row index is outside matrix bounds","Индекс строки находится за границами матрицы"},
        {"begin\nvar m:=new integer[1,1]; m.Col(2);\nend.","Column index is outside matrix bounds","Индекс столбца находится за границами матрицы"},
        {"begin\nvar m:=new integer[1,1]; m.SetRow(0,Arr(1,2));\nend.","Array length does not match matrix dimension","Длина массива не совпадает с размерностью матрицы"}}) {
        try { (void)run(source); require(false,"Expected bilingual matrix line error"); }
        catch (const abc::Error& caught) { require(caught.code=="E_RANGE" && caught.location.line==2 && std::string_view(caught.what())==english && caught.russian==russian,"Matrix operation range errors retain location and both languages"); }
    }
    abc::ExecutionOptions options; options.allocation_limit=40;
    error([&]{(void)run("begin Writeln(new integer[100,0].Rows); end.","",options);},"E_LIMIT");
    options={};options.instruction_limit=50;
    error([&]{(void)run("begin Writeln(new integer[100,0].RowsSeq.Count); end.","",options);},"E_LIMIT");
    options={};options.cancelled=[] { return true; };
    error([&]{(void)run("begin Writeln(new integer[1,1].Rows); end.","",options);},"E_CANCELLED");
    const auto program=abc::compile("begin var m:=new integer[1,2]; m.RowSeq(0).Count; m.RowsSeq.Count; end.");
    const auto op=std::find_if(program.code.begin(),program.code.end(),[](const auto& instruction){return instruction.op==abc::Op::matrix_operation;});
    abc::Values values{program,1000}; options={};
    auto m=values.matrix(op->type,1,2); m->items[0]->value=std::int32_t{1};m->items[1]->value=std::int32_t{2};
    const auto result_type=static_cast<abc::Type>(op->operand>>16),array_type=static_cast<abc::Type>((op->operand&65535U)>>4);
    const std::array<abc::Value,1> args{std::int32_t{0}};
    auto row=std::get<std::shared_ptr<abc::Aggregate>>(abc::matrix_operation(values,result_type,array_type,m,abc::MatrixMethod::row_sequence,args,options));
    auto cursor=abc::sequence_begin(values,row);
    require(std::get<std::int32_t>(abc::sequence_at(values,cursor,0,options))==1,"Matrix line reads its first value lazily");
    m->items[0]->value=std::int32_t{9};m->items[1]->value=std::int32_t{8};
    require(std::get<std::int32_t>(abc::sequence_at(values,cursor,0,options))==1 && std::get<std::int32_t>(abc::sequence_at(values,cursor,1,options))==8,"Matrix line caches Current and observes later unread element mutations");
    auto fresh=abc::sequence_begin(values,row);
    require(std::get<std::int32_t>(abc::sequence_at(values,fresh,0,options))==9,"Matrix line cursors are independent");
    for (const auto text:{"begin var m:=new integer[1,1]; m.Row(0); end.","begin var m:=new integer[1,1]; m.SetRow(0,Arr(1)); end."}) {
        const auto valid=abc::compile(text);
        for (const auto operand:{std::size_t{0},std::numeric_limits<std::size_t>::max()}) {
            auto bad=valid; for (auto& instruction:bad.code) if (instruction.op==abc::Op::matrix_operation) instruction.operand=operand;
            error([&]{abc::verify(bad);},"E_BYTECODE");
        }
    }
}

void array_views_library() {
    result("begin var a:=Arr(7,2,9,4); Writeln(a.Indices.ToArray,' ',Indices(a).ToArray,' ',PABCSystem.Indices(a).ToArray); Writeln(a.Indices(x->x>4).ToArray,' ',a.Indices((x,i)->x>i*3).ToArray); end.","[0,1,2,3] [0,1,2,3] [0,1,2,3]\n[0,2] [0,2]\n");
    result("begin var l:=new List<integer>; l.Add(10); l.Add(3); Writeln(l.Indices.ToArray,' ',l.Indices(x->x>5).ToArray,' ',Indices(l,(x,i)->x>i).ToArray); end.","[0,1] [0] [0,1]\n");
    result("begin var m:=MatrGen(2,3,(r,c)->r*10+c); Writeln(m.Indices(x->x>=10).ToArray,' ',m.Indices((x,r,c)->r=c).ToArray); Writeln(m.ElementsWithIndices.ToArray); Writeln(m.ElementsByRow.ToArray,' ',m.ElementsByCol.ToArray); end.","[(1,0),(1,1),(1,2)] [(0,0),(1,1)]\n[(0,0,0),(1,0,1),(2,0,2),(10,1,0),(11,1,1),(12,1,2)]\n[0,1,2,10,11,12] [0,10,1,11,2,12]\n");
    result("begin var m:=MatrGen(2,2,(r,c)->r*10+c); Writeln(PABCSystem.Indices(m,(x,r,c)->r=c).ToArray); Writeln(ElementsByRow(m).ToArray,' ',PABCSystem.ElementsByCol(m).ToArray,' ',ElementsWithIndices(m).ToArray); end.","[(0,0),(1,1)]\n[0,1,10,11] [0,10,1,11] [(0,0,0),(1,0,1),(10,1,0),(11,1,1)]\n");
    result("function Positive(x:integer):boolean; begin Result:=x>0; end; function Diagonal(x,r,c:integer):boolean; begin Result:=r=c; end; begin Writeln(Arr(-1,2,0).Indices(Positive).ToArray); var m:=new integer[2,2]; Writeln(m.Indices(Diagonal).ToArray); end.","[1]\n[(0,0),(1,1)]\n");
    result("begin var f:integer->boolean:=x->x>0; var a:=Arr(-1,2); var s:=a.Indices(f); f:=x->False; Writeln(s.ToArray,' ',a.Indices(f).ToArray); var g:(integer,integer)->boolean:=(x,i)->i=0; Writeln(a.Indices(g).ToArray); var h:(integer,integer,integer)->boolean:=(x,r,c)->r=c; Writeln(new integer[2,2].Indices(h).ToArray); end.","[1] []\n[0]\n[(0,0),(1,1)]\n");
    result("type R=record f:integer->boolean; end; function Make(k:integer):integer->boolean; begin Result:=x->x>k; end; begin var r:R; r.f:=Make(2); var a:=Arr(r.f); var l:=new List<integer->boolean>; l.Add(Make(4)); var source:=Arr(1,3,5); Writeln(source.Indices(r.f).ToArray,' ',source.Indices(a[0]).ToArray,' ',source.Indices(l[0]).ToArray,' ',source.Indices(Make(0)).ToArray); end.","[1,2] [1,2] [2] [0,1,2]\n");
    result("function Build(k:integer):sequence of integer; begin Result:=Arr(1,2,3).Indices(x->x>k); k:=1; end; begin var s:=Build(3); Writeln(s.ToArray,' ',s.ToArray); end.","[1,2] [1,2]\n");
    result("begin var calls:=0; var s:=Arr(1,2,3).Indices(x->begin Inc(calls); Result:=x>1; end); Writeln(calls,' ',s.First,' ',calls,' ',s.Count,' ',calls); Writeln(s.ToArray,' ',calls); end.","0 1 2 2 5\n[1,2] 8\n");
    result("begin var calls:=0; var m:=new integer[2,2]; var s:=m.Indices((x,r,c)->begin Inc(calls); Result:=r=c; end); Writeln(calls,' ',s.Take(1).ToArray,' ',calls); Writeln(s.ToArray,' ',calls); end.","0 [(0,0)] 1\n[(0,0),(1,1)] 5\n");
    result("begin var a:=Arr(1,2); var s:=a.Indices(x->x>1); a[0]:=9; Writeln(s.ToArray); var m:=new integer[1,2]; var rows:=m.ElementsByRow; m[0,1]:=7; Writeln(rows.ToArray); end.","[0,1]\n[0,7]\n");
    result("begin var a:=Arr(1,2); var s:=a.Indices(x->begin SetLength(a,1); Result:=x>0; end); Writeln(s.ToArray,' ',a.Length); end.","[0,1] 1\n");
    result("begin var l:=new List<integer>; l.Add(1); var indices:=l.Indices; l.Add(2); Writeln(indices.ToArray,' ',l.Indices.ToArray); var a:=Arr(1,2); var saved:=a.Indices; SetLength(a,1); Writeln(saved.ToArray); end.","[0] [0,1]\n[0,1]\n");
    result("begin var l:=new List<integer>; l.Add(1); l.Add(2); var s:=l.Indices(x->begin l.Add(9); Result:=True; end); Writeln(s.ToArray,' ',l.Count); end.","[0,1] 4\n");
    result("begin var l:=new List<integer>; l.Add(1); l.Add(2); var s:=l.Indices(x->begin l[1]:=7; Result:=x>1; end); Writeln(s.ToArray); end.","[1]\n");
    result("begin var l:=new List<integer>; l.Add(1); l.Add(2); Writeln(l.Indices(x->begin l.Clear; Result:=True; end).Take(1).ToArray); end.","[0]\n");
    runtime_error("begin var l:=new List<integer>; l.Add(1); l.Add(2); l.Indices(x->begin l.Clear; Result:=True; end).Count; end.","E_BOUNDS");
    result("begin var m:=new integer[2,2]; Writeln(m.Indices((x,r,c)->begin m[1,1]:=9; Result:=x>0; end).ToArray); end.","[(1,1)]\n");
    result("begin var s:=Arr(1,2).Indices(x->True); foreach var a in s do foreach var b in s do Write(a,':',b,';'); var m:=new integer[1,2]; var rows:=m.ElementsWithIndices; foreach var a in rows do foreach var b in rows do Write(a.Item3,':',b.Item3,';'); end.","0:0;0:1;1:0;1:1;0:0;0:1;1:0;1:1;");
    result("begin var a:=Arr(1,2,3); Writeln(a.Indices(x->x>1).Last,' ',a.Indices(x->x>1).ElementAt(1),' ',a.Indices(x->x>1).Contains(1)); var m:=new integer[2,3]; Writeln(m.ElementsByCol.Count,' ',m.ElementsWithIndices.First.Item3); end.","2 2 True\n6 0\n");
    result("type R=record n:integer; end; begin var r:R; r.n:=2; var a:=Arr(r); Writeln(a.Indices(x->begin x.n:=9; Result:=True; end).ToArray,' ',a[0].n); var m:=new R[1,1]; m[0,0].n:=3; Writeln(m.Indices(x->begin x.n:=9; Result:=True; end).ToArray,' ',m[0,0].n); var s:=m.ElementsByRow; var value:=s.First; value.n:=9; Writeln(m[0,0].n,' ',s.First.n); var pair:=m.ElementsWithIndices.First; var copy:=pair.Item1; copy.n:=20; Writeln(m[0,0].n,' ',pair.Item1.n); end.","[0] 2\n[(0,0)] 3\n3 3\n3 3\n");
    result("type A=array of integer; begin var m:=new A[1,1]; m[0,0]:=Arr(1); var t:=m.ElementsWithIndices.First; t.Item1[0]:=9; Writeln(m[0,0][0]); end.","9\n");
    result("begin var f:integer->boolean; var g:(integer,integer)->boolean; Writeln(new integer[0].Indices(f).Count,' ',new integer[0].Indices(g).Count); var l:=new List<integer>; Writeln(l.Indices(f).Count); var m:=new integer[0,3]; Writeln(m.Indices(f).Take(0).Count,' ',m.ElementsByCol.Count,' ',m.ElementsWithIndices.Count); end.","0 0\n0\n0 0 0\n");
    result("begin var a:array of integer; var m:array[,] of integer; var f:integer->boolean; Writeln(a.Indices(f).Take(0).Count,' ',m.Indices(f).Take(0).Count,' ',m.ElementsByRow.Take(0).Count); end.","0 0 0\n");
    result("begin Writeln(new integer[2147483647,0].ElementsByRow.Count,' ',new integer[0,2147483647].ElementsByCol.Count); end.","0 0\n");
    result("begin var m:=new boolean[1,2]; m[0,1]:=True; Writeln(m.Indices(x->x).ToArray,' ',m.ElementsByRow.ToArray); var a:=Arr(1bi,2bi); Writeln(a.Indices(x->x>1).ToArray); end.","[(0,1)] [False,True]\n[1]\n");
    for (int rows=0;rows<=4;++rows) for (int cols=0;cols<=4;++cols) {
        const auto matrix="MatrGen("+std::to_string(rows)+","+std::to_string(cols)+",(r,c)->r*10+c)";
        std::string by_row="[",by_col="[",coordinates="[";
        bool comma=false;
        for (int r=0;r<rows;++r) for (int c=0;c<cols;++c) {
            if (comma) { by_row+=","; coordinates+=","; } comma=true;
            by_row+=std::to_string(r*10+c);
            coordinates+="("+std::to_string(r*10+c)+","+std::to_string(r)+","+std::to_string(c)+")";
        }
        comma=false;
        for (int c=0;c<cols;++c) for (int r=0;r<rows;++r) { if (comma) by_col+=","; comma=true; by_col+=std::to_string(r*10+c); }
        by_row+="]\n";by_col+="]\n";coordinates+="]\n";
        result("begin var m:="+matrix+"; Writeln(m.ElementsByRow.ToArray); Writeln(m.ElementsByCol.ToArray); Writeln(m.ElementsWithIndices.ToArray); end.",by_row+by_col+coordinates);
    }
    for (const auto source:{
        "begin var a:array of integer; a.Indices.Take(0).Count; end.",
        "begin var l:List<integer>; l.Indices; end.",
        "begin var a:array of integer; a.Indices(x->True).Any; end.",
        "begin var f:integer->boolean; Arr(1).Indices(f).Any; end.",
        "begin var f:integer->boolean; Writeln(new integer[0,2].Indices(f).Count); end.",
        "begin var f:(integer,integer,integer)->boolean; Writeln(new integer[2,0].Indices(f).Count); end.",
        "begin var m:array[,] of integer; m.ElementsByRow.Any; end.",
        "begin var m:array[,] of integer; m.ElementsByCol.Any; end.",
        "begin var m:array[,] of integer; m.ElementsWithIndices.Any; end."}) runtime_error(source,"E_NIL");
    for (const auto source:{
        "begin Arr(1).Indices(x->x); end.",
        "begin Arr(1).Indices((x:real)->True); end.",
        "begin Arr(1).Indices((x,i,j)->True); end.",
        "begin Arr(1).Indices((var x:integer)->True); end.",
        "begin Writeln(new integer[2,2].Indices); end.",
        "begin Writeln(new integer[2,2].Indices((x,i)->True)); end.",
        "begin Seq(1).Indices; end.",
        "begin Arr(1).ElementsByRow; end.",
        "begin Writeln(new integer[2,2].ElementsByCol(1)); end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions options; options.instruction_limit=50;
    error([&]{(void)run("begin SeqGen(100,i->i).ToArray.Indices(x->False).Any; end.","",options);},"E_LIMIT");
    options={};options.cancelled=[] { return true; };
    error([&]{(void)run("begin Arr(1,2).Indices(x->False).Count; end.","",options);},"E_CANCELLED");
    const auto p=abc::compile("begin Writeln(new integer[2,2].Indices((x,r,c)->r=c).Count); end.");
    const auto op=std::find_if(p.code.begin(),p.code.end(),[](const auto& instruction){return instruction.op==abc::Op::array_view;});
    abc::Values values{p,500}; int calls=0; options={};
    values.invoke=[&](std::size_t,std::span<const abc::Value> actual)->abc::Value { ++calls; return std::get<std::int32_t>(actual[1])==std::get<std::int32_t>(actual[2]); };
    const auto callback=std::make_shared<abc::Aggregate>(); callback->type=static_cast<abc::Type>((op->operand&65535U)>>3); callback->routine=0;
    const auto source=values.matrix(op->type,2,2);
    const auto view=abc::array_view(values,static_cast<abc::Type>(op->operand>>16),source,abc::ArrayViewMethod::matching_indices,options,callback);
    auto cursor=abc::sequence_begin(values,view);
    require(abc::sequence_resume(values,cursor,0,options) && abc::sequence_resume(values,cursor,0,options) && calls==1,"Array view repeated resume does not invoke its predicate again");
    const auto current=std::get<std::shared_ptr<abc::Aggregate>>(abc::sequence_at(values,cursor,0,options));
    require(std::get<std::int32_t>(current->items[0]->value)==0 && std::get<std::int32_t>(current->items[1]->value)==0 && calls==1,"Array view Current retains its selected coordinates");
    require(abc::sequence_resume(values,cursor,1,options) && calls==4 && !abc::sequence_resume(values,cursor,2,options) && calls==4,"Array view scans skipped candidates once and does not call past completion");
    auto second=abc::sequence_begin(values,view);
    require(abc::sequence_resume(values,second,0,options) && calls==5 && !abc::sequence_known_length(second,values.location),"Array views have independent cursors and retain predicate calls for Count");
    options.cancelled=[] { return true; };
    auto stopped=abc::sequence_begin(values,view);
    error([&]{(void)abc::sequence_resume(values,stopped,0,options);},"E_CANCELLED");
    require(!values.sequence_depth,"Array view cancellation unwinds its depth guard");
    for (const auto text:{"begin Arr(1).Indices(x->True).Any; end.","begin Writeln(new integer[1,1].ElementsByRow.Count); end."}) {
        const auto p=abc::compile(text);
        for (const auto operand:{std::size_t{0},std::numeric_limits<std::size_t>::max()}) {
            auto bad=p; for (auto& op:bad.code) if (op.op==abc::Op::array_view) op.operand=operand;
            error([&]{abc::verify(bad);},"E_BYTECODE");
        }
    }
}

void combinatorics_library() {
    result("begin Writeln(Arr(1,2,3).Combinations(2).ToArray); Writeln(Arr(1,2,3).Permutations.ToArray); Writeln(Arr(1,2,3).Permutations(2).ToArray); end.","[[1,2],[1,3],[2,3]]\n[[1,2,3],[1,3,2],[2,1,3],[2,3,1],[3,1,2],[3,2,1]]\n[[1,2],[2,1],[1,3],[3,1],[2,3],[3,2]]\n");
    result("begin Writeln(Combinations(Seq(1,2,3),2).ToArray); Writeln(PABCSystem.Permutations(Arr(1,2)).ToArray); Writeln(Permutations(Seq(1,2,3),1).ToArray); end.","[[1,2],[1,3],[2,3]]\n[[1,2],[2,1]]\n[[1],[2],[3]]\n");
    result("begin Writeln('абв'.Combinations(2).ToArray,' ','абв'.Permutations(2).ToArray); Writeln('ab'.Permutations.ToArray,' ',Permutations('ab').ToArray); end.","[аб,ав,бв] [аб,ба,ав,ва,бв,вб]\n[ab,ba] [ab,ba]\n");
    result("begin Writeln(Arr(1,1,2).Combinations(2).ToArray); Writeln(Arr(1,1).Permutations.ToArray,' ','аа'.Permutations.ToArray); end.","[[1,1],[1,2],[1,2]]\n[[1,1],[1,1]] [аа,аа]\n");
    result("begin Writeln(Arr(3,1,2).Permutations.Take(2).ToArray); Writeln(Arr(1).Permutations.ToArray); Writeln(Arr(1,2).Combinations(2).ToArray); end.","[[3,1,2],[3,2,1]]\n[[1]]\n[[1,2]]\n");
    result("begin var l:=new List<integer>; l.Add(1); l.Add(2); Writeln(l.Combinations(1).ToArray,' ',l.Permutations.ToArray); end.","[[1],[2]] [[1,2],[2,1]]\n");
    result("begin var a:=Arr(1,2,3); var s:=a.Combinations(2); a[0]:=9; Writeln(s.ToArray,' ',s.ToArray); var p:=a.Permutations; a[1]:=8; Writeln(p.Take(2).ToArray); end.","[[9,2],[9,3],[2,3]] [[9,2],[9,3],[2,3]]\n[[9,8,3],[9,3,8]]\n");
    result("begin var a:=Arr(1,2,3); var s:sequence of integer:=a; var c:=s.Combinations(2); var p:=s.Permutations; a[0]:=9; Writeln(c.ToArray,' ',p.Take(2).ToArray); end.","[[1,2],[1,3],[2,3]] [[1,2,3],[1,3,2]]\n");
    result("begin var n:=0; var s:=SeqGen(3,i->begin Inc(n); Result:=i; end); var p:=s.Permutations(2); Writeln(n,' ',p.ToArray,' ',p.Count,' ',n); end.","3 [[0,1],[1,0],[0,2],[2,0],[1,2],[2,1]] 6 3\n");
    result("begin var a:=Arr(1,2,3); var s:=a.Combinations(2); foreach var row in s do begin Write(row,' '); a[0]:=9; row[0]:=77; end; Writeln(a); end.","[1,2] [9,3] [2,3] [9,2,3]\n");
    result("begin var a:=Arr(1,2); foreach var row in a.Permutations do begin Write(row,' '); a[0]:=9; row[0]:=77; end; end.","[1,2] [2,9] ");
    result("begin var a:=Arr(1,2,3); foreach var row in a.Permutations(2) do begin Write(row,' '); a[0]:=9; row[0]:=77; end; end.","[1,2] [2,1] [9,3] [3,9] [2,3] [3,2] ");
    result("begin var rows:=Arr(1,2,3).Combinations(2).ToArray; Writeln(rows[0]=rows[1]); rows[0][0]:=9; Writeln(rows[1]); var p:=Arr(1,2).Permutations.ToArray; Writeln(p[0]=p[1]); p[0][0]:=9; Writeln(p[1]); end.","False\n[1,3]\nFalse\n[2,1]\n");
    result("type R=record n:integer; end; begin var r:R; r.n:=1; var a:=Arr(r,r); var s:=a.Permutations; var rows:=s.ToArray; rows[0][0].n:=9; Writeln(a[0].n,' ',rows[1][0].n,' ',s.First[0].n); end.","1 1 1\n");
    result("type A=array of integer; begin var a:=new A[2]; var value:=Arr(1); a[0]:=value; a[1]:=value; var rows:=a.Combinations(1).ToArray; rows[0][0][0]:=9; Writeln(rows[1][0][0],' ',value[0]); end.","9 9\n");
    result("begin var s:=Arr(1,2).Permutations; foreach var a in s do foreach var b in s do Write(a,':',b,';'); end.","[1,2]:[1,2];[1,2]:[2,1];[2,1]:[1,2];[2,1]:[2,1];");
    result("begin var s:=Arr(1,2,3).Combinations(2); foreach var a in s do foreach var b in s.Take(1) do Write(a,':',b,';'); end.","[1,2]:[1,2];[1,3]:[1,2];[2,3]:[1,2];");
    result("begin var a:=new integer[0]; Writeln(a.Combinations(0).ToArray); Writeln(a.Permutations.First.Length,' ',a.Permutations.Take(1).Count); Writeln(a.Permutations(0).First.Length,' ',a.Permutations(0).Take(1).Count); Writeln(''.Combinations(0).Count,' ',''.Permutations.First.Length); end.","[[]]\n0 1\n0 1\n1 0\n");
    result("begin Writeln(Arr(1,2).Combinations(0).ToArray); Writeln(Arr(1,2).Permutations(0).First.Length); Writeln(Arr(1,2).Combinations(5).Take(0).Count,' ',Arr(1,2).Combinations(-1).Take(0).Count); end.","[[]]\n0\n0 0\n");
    result("begin var a:array of integer; Writeln(a.Combinations(-1).Take(0).Count,' ',a.Permutations.Take(0).Count,' ',a.Permutations(2).Take(0).Count); end.","0 0 0\n");
    result("begin var a:=Arr(1,2,3); Writeln(NextPermutation(a),' ',a); Writeln(PABCSystem.NextPermutation(a),' ',a); var last:=Arr(3,2,1); Writeln(NextPermutation(last),' ',last); Writeln(NextPermutation(Arr(1))); end.","True [1,3,2]\nTrue [2,1,3]\nFalse [3,2,1]\nFalse\n");
    result("begin var a:=Arr(1,1,2); repeat Write(a,' '); until not NextPermutation(a); end.","[1,1,2] [1,2,1] [2,1,1] ");
    result("procedure F(var x:integer;a:array of integer); begin NextPermutation(a); Inc(x,10); end; begin var a:=Arr(1,2,3); F(a[1],a); Writeln(a); end.","[1,13,2]\n");
    result("begin var a:=Arr(-2147483648,0,MaxInt); Writeln(NextPermutation(a),' ',a); end.","True [-2147483648,2147483647,0]\n");
    result("begin var a:=Arr(1,2); var action:()->boolean:=()->NextPermutation(a); Writeln(action(),' ',a); end.","True [2,1]\n");
    result("begin var s:=Permutations('🌍'); var row:=s.First; Writeln(row.Length,' ',Ord(row[1]),' ',Ord(row[2])); var c:='🌍'.Combinations(1).ToArray; Writeln(Ord(c[0][1]),' ',Ord(c[1][1])); end.","2 55356 57101\n55356 57101\n");
    for (const auto source:{
        "begin var a:array of integer; Writeln(a.Combinations(1).Any); end.",
        "begin var a:array of integer; Writeln(a.Permutations.Any); end.",
        "begin var a:array of integer; Writeln(a.Permutations(1).Any); end.",
        "begin var a:sequence of integer; a.Combinations(-1).Take(0).Count; end.",
        "begin var s:string:=nil; s.Permutations.Take(0).Count; end.",
        "begin var a:array of integer; NextPermutation(a); end."}) runtime_error(source,"E_NIL");
    for (const auto source:{
        "begin Arr(1).Combinations(-1).Any; end.",
        "begin var a:array of integer; a.Combinations(-1).Any; end.",
        "begin Arr(1).Permutations(-1).Any; end."}) runtime_error(source,"E_RANGE");
    for (const auto source:{
        "begin Writeln(new integer[0].Permutations.Count); end.",
        "begin Writeln(''.Permutations.Count); end.",
        "begin Arr(1,2).Permutations(0).Count; end.",
        "begin Arr(1,2).Combinations(3).First; end.",
        "begin Writeln(new integer[0].Combinations(1).Any); end.",
        "begin NextPermutation(new integer[0]); end."}) runtime_error(source,"E_BOUNDS");
    for (const auto source:{
        "begin Combinations(Arr(1)); end.",
        "begin Permutations(Arr(1),1,2); end.",
        "begin Arr(1).Combinations(1.5); end.",
        "begin Writeln(new integer[1,1].Permutations); end.",
        "begin NextPermutation(Arr(1.0,2.0)); end.",
        "begin NextPermutation(new List<integer>); end.",
        "begin NextPermutation(Arr(1),2); end."}) compile_error(source,"E_TYPE");
    const auto failed=[&](std::string_view source,std::string_view code,std::string_view output) {
        const auto p=abc::compile(source); std::istringstream in; std::ostringstream out;
        error([&]{abc::execute(p,in,out);},code,source); require(out.str()==output,"Combinatorics retains source error timing");
    };
    failed("begin var s:=SeqGen(1,i->begin Write('source'); Result:=i; end); s.Combinations(-1).Any; end.","E_RANGE","source");
    failed("begin foreach var row in new integer[0].Permutations do Writeln(row); end.","E_BOUNDS","[]\n");
    failed("begin foreach var row in Arr(1).Permutations(0) do Writeln(row); end.","E_BOUNDS","[]\n");
    for (int n=1;n<=5;++n) {
        std::vector<int> order(static_cast<std::size_t>(n)); std::iota(order.begin(),order.end(),0);
        std::string source="Arr(",expected;
        for (int i=0;i<n;++i) { if (i) source+=","; source+=std::to_string(i); } source+=")";
        do {
            expected+="[";
            for (int i=0;i<n;++i) { if (i) expected+=","; expected+=std::to_string(order[static_cast<std::size_t>(i)]); }
            expected+="]\n";
        } while (std::next_permutation(order.begin(),order.end()));
        result("begin foreach var row in "+source+".Permutations do Writeln(row); end.",expected);
        for (int width=0;width<=n;++width) {
            std::vector<std::vector<int>> subsets;
            for (int mask=0;mask<(1<<n);++mask) {
                std::vector<int> row;
                for (int bit=0;bit<n;++bit) if ((mask>>bit)&1) row.push_back(bit);
                if (static_cast<int>(row.size())==width) subsets.push_back(std::move(row));
            }
            std::sort(subsets.begin(),subsets.end()); expected="[";
            for (std::size_t i=0;i<subsets.size();++i) {
                if (i) expected+=","; expected+="[";
                for (std::size_t j=0;j<subsets[i].size();++j) { if (j) expected+=","; expected+=std::to_string(subsets[i][j]); }
                expected+="]";
            }
            expected+="]\n";
            result("begin Writeln("+source+".Combinations("+std::to_string(width)+").ToArray); end.",expected);
        }
    }
    abc::ExecutionOptions options; options.instruction_limit=40;
    error([&]{(void)run("begin Arr(1,2,3,4,5).Permutations.Count; end.","",options);},"E_LIMIT");
    options={}; options.allocation_limit=35;
    error([&]{(void)run("begin Arr(1,2,3).Permutations.ToArray; end.","",options);},"E_LIMIT");
    options={}; options.cancelled=[] { return true; };
    error([&]{(void)run("begin Arr(1,2).Combinations(1).Any; end.","",options);},"E_CANCELLED");
    auto p=abc::compile("begin Arr(1,2).Combinations(1).Count; Arr(1,2).Permutations.Count; Arr(1,2).Permutations(1).Count; end.");
    for (const auto opcode:{abc::Op::combinations,abc::Op::permutations,abc::Op::partial_permutations}) {
        auto bad=p;
        for (auto& instruction:bad.code) if (instruction.op==opcode) instruction.operand=0;
        error([&]{abc::verify(bad);},"E_BYTECODE");
    }
    p=abc::compile("begin NextPermutation(Arr(1,2)); end.");
    for (int variant=0;variant<2;++variant) {
        auto bad=p; for (auto& instruction:bad.code) if (instruction.op==abc::Op::next_permutation) {
            if (!variant) instruction.operand=1; else instruction.type=abc::Type::integer;
        }
        error([&]{abc::verify(bad);},"E_BYTECODE");
    }
}

void cartesian_library() {
    result("begin Writeln(Cartesian(Seq(1,2),Seq(10,20)).ToArray); Writeln(Seq(1,2).Cartesian('ab').ToArray); end.","[(1,10),(1,20),(2,10),(2,20)]\n[(1,a),(1,b),(2,a),(2,b)]\n");
    result("begin Writeln(Cartesian(Seq(1,2),Seq(10),Seq(True,False)).ToArray); Writeln(Cartesian(Seq(1),Seq(2),Seq(3),Seq(4)).ToArray); Writeln(Cartesian(Seq(1),Seq(2),Seq(3),Seq(4),Seq(5)).ToArray); end.","[(1,10,True),(1,10,False),(2,10,True),(2,10,False)]\n[(1,2,3,4)]\n[(1,2,3,4,5)]\n");
    result("begin Writeln(Cartesian(Seq(1,2),Seq(10,20),(a,b)->a+b).ToArray); Writeln(Cartesian(Seq(1),Seq(2),Seq(3),(a,b,c)->a+b+c).ToArray); Writeln(Seq(1).Cartesian(Seq(2),Seq(3),Seq(4),(a,b,c,d)->a+b+c+d).ToArray); Writeln(Cartesian(Seq(1),Seq(2),Seq(3),Seq(4),Seq(5),(a,b,c,d,e)->a+b+c+d+e).ToArray); end.","[11,21,12,22]\n[6]\n[10]\n[15]\n");
    result("begin Writeln(PABCSystem.Cartesian(Arr(1,2),'Яx',(n,c)->IntToStr(n)+c).ToArray); var l:=new List<integer>; l.Add(10); l.Add(20); Writeln('ab'.Cartesian(l).ToArray); end.","[1Я,1x,2Я,2x]\n[(a,10),(a,20),(b,10),(b,20)]\n");
    result("function Sum(a,b:integer):integer; begin Result:=a+b; end; begin Writeln(Cartesian(Seq(1,2),Seq(10,20),Sum).ToArray); var f:(integer,integer)->integer:=Sum; Writeln(Cartesian(Seq(1),Seq(2),f).ToArray); f:=(a,b)->a*b; Writeln(Cartesian(Seq(2),Seq(3),f).First); end.","[11,21,12,22]\n[3]\n6\n");
    result("function Build(k:integer):sequence of integer; begin Result:=Cartesian(Seq(1,2),Seq(3,4),(a,b)->a+b+k); k:=10; end; begin var s:=Build(2); Writeln(s.ToArray,' ',s.ToArray); end.","[14,15,15,16] [14,15,15,16]\n");
    result("type R=record f:(integer,integer)->integer; end; function Make(k:integer):(integer,integer)->integer; begin Result:=(a,b)->a+b+k; end; begin var r:R; r.f:=Make(5); var a:=Arr(r.f); var l:=new List<(integer,integer)->integer>; l.Add(Make(10)); Writeln(Cartesian(Seq(1),Seq(2),r.f).First,' ',Cartesian(Seq(1),Seq(2),a[0]).First,' ',Cartesian(Seq(1),Seq(2),l[0]).First,' ',Cartesian(Seq(1),Seq(2),Make(20)).First); end.","8 8 13 23\n");
    result("begin var calls:=0; var f:(integer,integer)->integer:=(a,b)->begin Inc(calls); Result:=a+b; end; var s:=Cartesian(Seq(1,2),Seq(10,20),f); f:=(a,b)->0; Writeln(calls,' ',s.First,' ',calls,' ',s.Count,' ',calls); Writeln(s.ToArray,' ',calls); end.","0 11 1 4 5\n[11,21,12,22] 9\n");
    result("begin var a:=SeqGen(2,i->begin Write('A',i); Result:=i; end); var b:=SeqGen(2,i->begin Write('B',i); Result:=i; end); var s:=Cartesian(a,b,(x,y)->x*10+y); Writeln('start'); foreach var n in s do Write('=',n,';'); end.","start\nA0B0=0;B1=1;A1B0=10;B1=11;");
    result("begin var a:=Arr(1); var b:=SeqGen(2,i->begin a[0]:=9; Result:=i; end); Writeln(Cartesian(a,b).ToArray); end.","[(1,0),(1,1)]\n");
    result("begin var s:=Cartesian(Seq(1,2),'ab'); foreach var a in s do foreach var b in s.Take(1) do Write(a.Item1,a.Item2,':',b.Item1,b.Item2,';'); end.","1a:1a;1b:1a;2a:1a;2b:1a;");
    result("begin var missing:sequence of integer; Writeln(Cartesian(SeqFill(0,1),missing).Count); Writeln(Cartesian(Seq(1),SeqFill(0,1),missing).Count); end.","0\n0\n");
    result("begin var f:(integer,integer)->integer; var a:sequence of integer; Writeln(Cartesian(a,a,f).Take(0).Count); var s:=Cartesian(a,a,f); Writeln('created'); end.","0\ncreated\n");
    result("begin var l:=new List<integer>; l.Add(1); l.Add(2); var s:=Cartesian(l,Seq(10,20),(a,b)->begin l.Add(3); Result:=a+b; end); Writeln(s.Take(2).ToArray); end.","[11,21]\n");
    runtime_error("begin var l:=new List<integer>; l.Add(1); l.Add(2); Cartesian(l,Seq(10,20),(a,b)->begin l.Add(3); Result:=a+b; end).Take(3).Count; end.","E_MODIFIED");
    runtime_error("begin var l:=new List<integer>; l.Add(1); l.Add(2); Cartesian(Seq(10),l,(a,b)->begin l.Add(3); Result:=a+b; end).Take(2).Count; end.","E_MODIFIED");
    result("type R=record n:integer; end; begin var r:R; r.n:=1; var s:=Cartesian(Arr(r),Seq(10,20),(x,y)->begin x.n:=x.n+y; Result:=x.n; end); Writeln(s.ToArray,' ',r.n); end.","[11,21] 1\n");
    result("begin Writeln(Arr(1,2).CartesianPower(2).ToArray); Writeln(CartesianPower(Arr(1,2),2).ToArray); Writeln(Cartesian(Arr(1,2),2).ToArray); Writeln(PABCSystem.CartesianPower(Arr(1,2),1).ToArray); end.","[[1,1],[1,2],[2,1],[2,2]]\n[[1,1],[1,2],[2,1],[2,2]]\n[[1,1],[1,2],[2,1],[2,2]]\n[[1],[2]]\n");
    result("begin Writeln('ab'.CartesianPower(2).ToArray,' ','Яx'.Cartesian(2).ToArray); Writeln(CartesianPower('ab',1).ToArray,' ',PABCSystem.Cartesian('ab',0).ToArray); end.","[aa,ab,ba,bb] [ЯЯ,Яx,xЯ,xx]\n[a,b] []\n");
    result("begin Writeln(Seq(1,2).CartesianPower(2).ToArray); var l:=new List<integer>; l.Add(3); l.Add(4); Writeln(l.Cartesian(2).ToArray); end.","[[1,1],[1,2],[2,1],[2,2]]\n[[3,3],[3,4],[4,3],[4,4]]\n");
    result("begin Writeln(new integer[0].CartesianPower(0).Count,' ',new integer[0].CartesianPower(0).First.Length); Writeln(new integer[0].CartesianPower(MaxInt).Count); Writeln(''.CartesianPower(0).Count,' ',''.CartesianPower(1).Count); end.","1 0\n0\n1 0\n");
    result("begin var a:=Arr(1,2); var s:=a.CartesianPower(2); a[0]:=9; Writeln(s.ToArray,' ',s.ToArray); var rows:=s.ToArray; Writeln(rows[0]=rows[1]); rows[0][0]:=77; Writeln(rows[1],' ',a); end.","[[9,9],[9,2],[2,9],[2,2]] [[9,9],[9,2],[2,9],[2,2]]\nFalse\n[9,2] [9,2]\n");
    result("begin var a:=Arr(1,2); var s:=a.CartesianPower(2); foreach var row in s do begin Write(row,' '); a[0]:=9; row[0]:=-1; end; end.","[1,1] [9,2] [2,9] [2,2] ");
    result("begin var a:=Arr(1,2); var s:sequence of integer:=a; var power:=s.CartesianPower(2); a[0]:=9; Writeln(power.ToArray); var l:=new List<integer>; l.Add(3); var p:=l.CartesianPower(1); l[0]:=8; Writeln(p.ToArray); end.","[[1,1],[1,2],[2,1],[2,2]]\n[[3]]\n");
    result("begin var calls:=0; var s:=SeqGen(2,i->begin Inc(calls); Result:=i; end); var p:=s.CartesianPower(2); Writeln(calls,' ',p.ToArray,' ',p.ToArray,' ',calls); end.","2 [[0,0],[0,1],[1,0],[1,1]] [[0,0],[0,1],[1,0],[1,1]] 2\n");
    result("begin var a:=Arr(1); var p:=a.CartesianPower(1); var rows:=new List<array of integer>; foreach var row in p do rows.Add(row); foreach var row in p do rows.Add(row); Writeln(rows[0]=rows[1]); end.","False\n");
    result("type R=record n:integer; end; begin var r:R; r.n:=2; var a:=Arr(r); var p:=a.CartesianPower(1); var row:=p.First; row[0].n:=9; Writeln(a[0].n,' ',p.First[0].n); end.","2 2\n");
    result("type A=array of integer; begin var a:=Arr(1); var outer:=new A[1]; outer[0]:=a; var p:=outer.CartesianPower(2).First; p[0][0]:=7; Writeln(a[0],' ',p[1][0]); end.","7 7\n");
    result("begin var s:sequence of integer:=Seq(1,2); var p:=s.CartesianPower(-1); Writeln(p.Take(0).Count); Writeln(Arr(1).CartesianPower(-1).Take(0).Count); end.","0\n0\n");
    result("begin var a:array of integer; Writeln(a.CartesianPower(-1).Take(0).Count); Writeln(Arr(1).CartesianPower(MaxInt).Take(0).Count); end.","0\n0\n");
    result("begin var log:=''; var a:=SeqGen(2,i->begin log:=log+IntToStr(i); Result:=i; end); var p:=a.CartesianPower(-1); Writeln(log,' ',p.Take(0).Count); end.","01 0\n");
    result("begin var s:sequence of string:='🌍'.CartesianPower(1); var a:=s.ToArray; Writeln(a.Length,' ',Ord(a[0][1]),' ',Ord(a[1][1])); end.","2 55356 57101\n");
    result("function Cartesian(n:integer):integer; begin Result:=n+1; end; begin Writeln(Cartesian(2),' ',PABCSystem.Cartesian(Arr(1),Arr(2)).First); end.","3 (1,2)\n");
    for (int width=0;width<=5;++width) {
        std::string expected="[";
        for (int mask=0;mask<(1<<width);++mask) {
            if (mask) expected+=",";
            expected+="[";
            for (int bit=width-1;bit>=0;--bit) { if (bit!=width-1) expected+=","; expected+=((mask>>bit)&1) ? "1" : "0"; }
            expected+="]";
        }
        expected+="]\n";
        result("begin Writeln(Arr(0,1).CartesianPower("+std::to_string(width)+").ToArray); end.",expected);
        result("begin Writeln(Seq(0,1).Cartesian("+std::to_string(width)+").ToArray); end.",expected);
    }
    for (const auto source:{
        "begin var s:sequence of integer; Cartesian(s,Seq(1)).Any; end.",
        "begin var s:sequence of integer; Cartesian(Seq(1),s).Any; end.",
        "begin var a:array of integer; a.CartesianPower(0).Any; end.",
        "begin var s:sequence of integer; s.CartesianPower(-1).Take(0).Count; end.",
        "begin var s:string:=nil; s.CartesianPower(-1).Take(0).Count; end."}) runtime_error(source,"E_NIL");
    for (const auto source:{
        "begin Arr(1).CartesianPower(-1).Any; end.",
        "begin var a:array of integer; a.CartesianPower(-1).Any; end.",
        "begin Writeln(''.CartesianPower(-1).Any); end.",
        "begin Seq(1).Cartesian(-1).Any; end."}) runtime_error(source,"E_RANGE");
    for (const auto source:{
        "begin Cartesian(Seq(1)); end.",
        "begin Cartesian(Seq(1),Seq(2),Seq(3),Seq(4),Seq(5),Seq(6)); end.",
        "begin Cartesian(Seq(1),Seq(2),x->x); end.",
        "begin Cartesian(Seq(1),Seq(2),(a,b)->Writeln(a)); end.",
        "begin Cartesian(Seq(1),Seq(2),(a:real;b:integer)->a+b); end.",
        "begin Cartesian(Seq(1),Seq(2),(var a:integer;b:integer)->a+b); end.",
        "begin CartesianPower(Seq(1)); end.",
        "begin Arr(1).CartesianPower(2.5); end.",
        "begin Writeln(new integer[1,1].CartesianPower(2)); end."}) compile_error(source,"E_TYPE");
    const auto failed=[&](std::string_view source,std::string_view code,std::string_view output) {
        const auto p=abc::compile(source); std::istringstream in; std::ostringstream out;
        error([&]{abc::execute(p,in,out);},code,source); require(out.str()==output,"Cartesian source errors preserve callback timing");
    };
    runtime_error("begin var f:(integer,integer)->integer; Cartesian(SeqFill(0,1),Seq(1),f).Any; end.","E_ARGUMENT");
    failed("begin var s:=SeqGen(1,i->begin Write('source'); Result:=i; end); var f:(integer,integer)->integer; Cartesian(s,s,f).Any; end.","E_ARGUMENT","");
    failed("begin var s:=SeqGen(1,i->begin Write('source'); Result:=i; end); s.CartesianPower(-1).Any; end.","E_RANGE","source");
    failed("begin Cartesian(Seq(1),Iterate(MaxInt,x->x+1)).Count; end.","E_OVERFLOW","");
    try { (void)run("begin\n Arr(1).CartesianPower(-1).Any;\nend."); require(false,"Expected bilingual CartesianPower range error"); }
    catch (const abc::Error& caught) { require(caught.code=="E_RANGE" && caught.location.line==2 && std::string_view(caught.what())=="Cartesian power cannot be negative" && caught.russian=="Степень декартова произведения не может быть отрицательной","CartesianPower range error retains location and both languages"); }
    abc::ExecutionOptions options; options.instruction_limit=120;
    error([&]{(void)run("begin Cartesian(Iterate(1,x->x+1),SeqFill(0,1)).Any; end.","",options);},"E_LIMIT");
    error([&]{(void)run("begin Arr(1,2).CartesianPower(5).Count; end.","",options);},"E_LIMIT");
    options={}; options.allocation_limit=30;
    error([&]{(void)run("begin Arr(1).CartesianPower(100).Any; end.","",options);},"E_LIMIT");
    options={}; options.cancelled=[] { return true; };
    error([&]{(void)run("begin Cartesian(Seq(1),Seq(2)).Any; end.","",options);},"E_CANCELLED");
    const auto cursor_program=abc::compile("begin Cartesian(Seq(1,2),Seq(10,20),(a,b)->a+b).Count; Arr(1).CartesianPower(2).Count; end.");
    const auto find=[&](abc::CompoundKind kind,abc::Type element) {
        for (std::size_t i=0;i<cursor_program.types.size();++i)
            if (cursor_program.types[i].kind==kind && cursor_program.types[i].element==element) return static_cast<abc::Type>(64+i);
        throw std::runtime_error("Missing Cartesian test type");
    };
    const auto array_type=find(abc::CompoundKind::array,abc::Type::integer),seq_type=find(abc::CompoundKind::sequence,abc::Type::integer);
    abc::Values values{cursor_program,1000}; int calls=0;
    values.invoke=[&](std::size_t,std::span<const abc::Value> actual)->abc::Value { ++calls; return std::get<std::int32_t>(actual[0])+std::get<std::int32_t>(actual[1]); };
    const auto target=std::make_shared<abc::Aggregate>(); target->routine=0;
    for (std::size_t i=0;i<cursor_program.types.size();++i) if (cursor_program.types[i].kind==abc::CompoundKind::callable) target->type=static_cast<abc::Type>(64+i);
    auto a=values.array(array_type,2),b=values.array(array_type,2);
    a->items[0]->value=std::int32_t{1}; a->items[1]->value=std::int32_t{2};
    b->items[0]->value=std::int32_t{10}; b->items[1]->value=std::int32_t{20};
    options={};
    auto product=abc::sequence_cartesian(values,seq_type,{abc::sequence_create(values,seq_type,a,abc::SequenceProvider::array),abc::sequence_create(values,seq_type,b,abc::SequenceProvider::array)},0,options,target);
    auto cursor=abc::sequence_begin(values,product);
    require(abc::sequence_resume(values,cursor,0,options) && std::get<std::int32_t>(abc::sequence_at(values,cursor,0,options))==11
        && abc::sequence_resume(values,cursor,0,options) && calls==1,"Cartesian caches Current and repeated resume without repeating callbacks");
    require(abc::sequence_resume(values,cursor,1,options) && std::get<std::int32_t>(abc::sequence_at(values,cursor,1,options))==21 && calls==2,"Cartesian advances its inner cursor before the outer cursor");
    auto independent=abc::sequence_begin(values,product);
    require(abc::sequence_resume(values,independent,0,options) && calls==3,"Cartesian cursors start independently");
    const auto power_type=find(abc::CompoundKind::sequence,array_type);
    auto power_source=abc::sequence_cartesian_power(values,power_type,array_type,array_type,a,2,options);
    auto power_cursor=abc::sequence_begin(values,power_source);
    const auto first=std::get<std::shared_ptr<abc::Aggregate>>(abc::sequence_at(values,power_cursor,0,options));
    const auto again=std::get<std::shared_ptr<abc::Aggregate>>(abc::sequence_at(values,power_cursor,0,options));
    require(first==again && !abc::sequence_known_length(power_cursor,values.location),"CartesianPower caches a yielded array while Count still enumerates");
    const auto second=std::get<std::shared_ptr<abc::Aggregate>>(abc::sequence_at(values,power_cursor,1,options));
    require(first!=second && std::get<std::int32_t>(second->items[0]->value)==1 && std::get<std::int32_t>(second->items[1]->value)==2,"CartesianPower allocates a distinct array for each result");
    error([&]{(void)abc::sequence_resume(values,power_cursor,3,options);},"E_BYTECODE");
    const auto good=abc::compile("begin Cartesian(Seq(1),Seq(2)).Count; end.");
    for (const auto operand:{std::size_t{511},std::size_t{4}<<9,std::numeric_limits<std::size_t>::max()}) {
        auto bad=good; for (auto& op:bad.code) if (op.op==abc::Op::sequence_cartesian) op.operand=operand;
        error([&]{abc::verify(bad);},"E_BYTECODE");
    }
    auto bad=good;
    for (auto& op:bad.code) if (op.op==abc::Op::sequence_cartesian) op.type=abc::Type::integer;
    error([&]{abc::verify(bad);},"E_BYTECODE");
    const auto power=abc::compile("begin Arr(1,2).CartesianPower(2).Count; end.");
    for (const auto operand:{std::size_t{0},std::numeric_limits<std::size_t>::max()}) {
        bad=power; for (auto& op:bad.code) if (op.op==abc::Op::cartesian_power) op.operand=operand;
        error([&]{abc::verify(bad);},"E_BYTECODE");
    }
    bad=power; for (auto& op:bad.code) if (op.op==abc::Op::cartesian_power) op.type=abc::Type::string;
    error([&]{abc::verify(bad);},"E_BYTECODE");
    bad=abc::compile("begin Cartesian(Seq(1),Seq(2),(a,b)->a+b).Any; end.");
    for (auto& op:bad.code) if (op.op==abc::Op::sequence_cartesian_value) op.operand|=std::size_t{4}<<16;
    error([&]{abc::verify(bad);},"E_BYTECODE");
}

void generators_library() {
    result("begin Writeln(SeqGen(4,i->i*2).ToArray,' ',ArrGen(3,i->i+10)); Writeln(SeqGen(3,i->i,5).ToArray,' ',ArrGen(3,i->i,-2)); end.","[0,2,4,6] [10,11,12]\n[5,6,7] [-2,-1,0]\n");
    result("begin Writeln(SeqGen(0,i->i).Count,' ',ArrGen(0,i->i).Length); end.","0 0\n");
    result("begin Writeln(SeqGen(5,1,x->x*2).ToArray,' ',ArrGen(5,1,x->x*2)); Writeln(SeqGen(8,0,1,(a,b)->a+b).ToArray,' ',ArrGen(8,0,1,(a,b)->a+b)); end.","[1,2,4,8,16] [1,2,4,8,16]\n[0,1,1,2,3,5,8,13] [0,1,1,2,3,5,8,13]\n");
    result("begin Writeln(Iterate(2,x->x+3).Take(4).ToArray,' ',2.Iterate(x->x+3).Take(4).ToArray); Writeln(Iterate(2,3,(a,b)->a+b).Take(5).ToArray,' ',2.Iterate(3,(a,b)->a+b).Take(5).ToArray); end.","[2,5,8,11] [2,5,8,11]\n[2,3,5,8,13] [2,3,5,8,13]\n");
    result("begin Writeln(SeqWhile(1,x->x*2,x->x<20).ToArray); Writeln(SeqWhile(0,1,(a,b)->a+b,x->x<10).ToArray); Writeln(SeqWhile(1,x->x+1,x->False).ToArray); end.","[1,2,4,8,16]\n[0,1,1,2,3,5,8]\n[]\n");
    result("uses PABCSystem; begin Writeln(PABCSystem.SeqGen(3,i->i).ToArray,' ',PABCSystem.ArrGen(3,2,x->x+1)); Writeln(PABCSystem.Iterate(1,x->x+1).Take(2).ToArray,' ',PABCSystem.SeqWhile(1,x->x+1,x->x<3).ToArray); Writeln(PABCSystem.MatrGen(1,2,(r,c)->r+c)); end.","[0,1,2] [2,3,4]\n[1,2] [1,2]\n[[0,1]]\n");
    result("function SeqGen(n:integer):integer; begin Result:=n+1; end; begin Writeln(SeqGen(3),' ',PABCSystem.SeqGen(2,i->i).ToArray); end.","4 [0,1]\n");
    result("type R=record Iterate:integer->integer; end; begin var r:R; r.Iterate:=x->x+2; Writeln(r.Iterate(3)); end.","5\n");
    result("function Square(i:integer):integer; begin Result:=i*i; end; function Next(x:integer):integer; begin Result:=x+1; end; begin Writeln(ArrGen(3,Square),' ',SeqGen(3,4,Next).ToArray); end.","[0,1,4] [4,5,6]\n");
    result("begin var f:integer->integer:=x->x+1; var s:=SeqGen(3,f); f:=x->x+20; Writeln(s.ToArray,' ',ArrGen(2,f)); end.","[1,2,3] [20,21]\n");
    result("type R=record f:integer->integer; end; function Make(k:integer):integer->integer; begin Result:=x->x+k; end; begin var r:R; r.f:=Make(2); var a:=Arr(r.f); var l:=new List<integer->integer>; l.Add(Make(3)); Writeln(SeqGen(2,r.f).ToArray,' ',ArrGen(2,a[0]),' ',SeqGen(2,l[0]).ToArray,' ',ArrGen(2,Make(5))); end.","[2,3] [2,3] [3,4] [5,6]\n");
    result("var calls:integer; function F(i:integer):integer; begin Inc(calls); Result:=i; end; begin var s:=SeqGen(3,F); Writeln(calls); Writeln(s.Take(2).ToArray,' ',calls); Writeln(s.ToArray,' ',calls); Writeln(s.Count,' ',calls); Writeln(ArrGen(3,F),' ',calls); end.","0\n[0,1] 2\n[0,1,2] 5\n3 8\n[0,1,2] 11\n");
    result("var calls:integer; function Next(x:integer):integer; begin Inc(calls); Result:=x+1; end; begin var s:=SeqGen(3,10,Next); Writeln(calls,' ',s.Take(1).ToArray,' ',calls); Writeln(s.ToArray,' ',calls,' ',s.ToArray,' ',calls); Writeln(ArrGen(3,10,Next),' ',calls); end.","0 [10] 0\n[10,11,12] 2 [10,11,12] 4\n[10,11,12] 6\n");
    result("var calls:integer; function Next(a,b:integer):integer; begin Inc(calls); Result:=a+b; end; begin Writeln(SeqGen(1,10,20,Next).ToArray,' ',calls); Writeln(SeqGen(2,10,20,Next).ToArray,' ',calls); Writeln(SeqGen(4,1,2,Next).ToArray,' ',calls); Writeln(ArrGen(2,1,2,Next),' ',calls); end.","[10] 0\n[10,20] 0\n[1,2,3,5] 2\n[1,2] 2\n");
    result("begin var calls:=0; var s:=SeqWhile(1,x->begin Inc(calls); Result:=x+1; end,x->x<4); Writeln(s.ToArray,' ',calls); Writeln(s.ToArray,' ',calls); end.","[1,2,3] 3\n[1,2,3] 6\n");
    result("begin var s:=SeqGen(2,i->i); foreach var a in s do foreach var b in s do Write(a,':',b,' '); end.","0:0 0:1 1:0 1:1 ");
    result("begin var s:=Iterate(1,x->x+1); foreach var a in s.Take(2) do foreach var b in s.Take(2) do Write(a,':',b,' '); end.","1:1 1:2 2:1 2:2 ");
    result("function Build(k:integer):sequence of integer; begin Result:=SeqGen(3,i->i+k); k:=10; end; begin var a:=Build(2); Writeln(a.ToArray,' ',a.ToArray); end.","[10,11,12] [10,11,12]\n");
    result("function Build(k:integer):sequence of integer; begin Result:=Iterate(k,x->x+k); k:=10; end; begin var a:=Build(2); Writeln(a.Take(3).ToArray,' ',a.Take(3).ToArray); end.","[2,12,22] [2,12,22]\n");
    result("begin Writeln(SeqGen(3,'a',x->Chr(Ord(x)+1)).ToArray); Writeln(ArrGen(3,'я'+'',x->x+'я')); Writeln(ArrGen(3,False,x->not x)); Writeln(SeqGen(3,1,(x:int64)->x+1).ToArray); end.","[a,b,c]\n[я,яя,яяя]\n[False,True,False]\n[1,2,3]\n");
    result("begin Writeln(SeqGen(3,BigInteger(1),x->x*2).ToArray); Writeln(MatrGen(2,2,(r,c)->r*10+c)); end.","[1,2,4]\n[[0,1],[10,11]]\n");
    result("begin var calls:=''; var m:=MatrGen(2,3,(r,c)->begin calls:=calls+IntToStr(r)+IntToStr(c); Result:=r*10+c; end); Writeln(calls,' ',m); end.","000102101112 [[0,1,2],[10,11,12]]\n");
    result("begin var f:(integer,integer)->integer; var m:=MatrGen(2147483647,0,f); Writeln(m.GetLength(0),' ',m.GetLength(1)); Writeln(MatrGen(0,3,f).GetLength(1)); end.","2147483647 0\n3\n");
    result("begin var f:integer->integer; var g:(integer,integer)->integer; Writeln(ArrGen(1,7,f),' ',ArrGen(2,1,2,g)); Writeln(Iterate(7,f).Take(0).Count,' ',SeqGen(1,7,f).Take(0).Count); Writeln(SeqWhile(7,f,x->True).Take(0).Count); end.","[7] [1,2]\n0 0\n0\n");
    result("begin Writeln(ArrGen(1,7,nil),' ',ArrGen(2,1,2,nil)); Writeln(Iterate(1,nil).Take(0).Count); end.","[7] [1,2]\n0\n");
    result("begin Writeln(ArrGen(1,i->i,MaxInt),' ',SeqGen(0,i->i,MaxInt).Count); end.","[2147483647] 0\n");
    // Record state is copied; references inside records remain shared.
    result(R"(type R=record n:integer; end;
function Next(r:R):R; begin Inc(r.n); Result:=r; end;
begin var r:R; r.n:=1; var s:=SeqGen(3,r,Next); r.n:=99; foreach var v in s do begin Write(v.n,' '); var copy:=v; copy.n:=77; end; Writeln(s.Select(x->x.n).ToArray,' ',r.n); Writeln(ArrGen(3,r,Next).Select(x->x.n).ToArray); end.)","1 2 3 [1,2,3] 99\n[99,100,101]\n");
    result(R"(type R=record n:integer; end;
function Next(a,b:R):R; begin a.n:=a.n+b.n; Result:=a; end;
begin var a:R; var b:R; a.n:=1; b.n:=2; Writeln(SeqGen(5,a,b,Next).Select(x->x.n).ToArray,' ',ArrGen(5,a,b,Next).Select(x->x.n).ToArray,' ',a.n,' ',b.n); end.)","[1,2,3,5,8] [1,2,3,5,8] 1 2\n");
    result(R"(function Next(a:array of integer):array of integer;
begin Inc(a[0]); Result:=a; end;
begin var a:=Arr(1); var s:=Iterate(a,Next); foreach var x in s.Take(3) do begin Write(x[0],' '); Inc(x[0],10); end; Writeln(a[0]); end.)","1 12 23 33\n");
    result("var log:string; function N:integer; begin log:=log+'N'; Result:=2; end; function F:integer->integer; begin log:=log+'F'; Result:=i->i; end; function Start:integer; begin log:=log+'S'; Result:=5; end; begin var s:=SeqGen(N(),F(),Start()); Writeln(log,' ',s.ToArray); end.","NFS [5,6]\n");
    result("var log:string; function N:integer; begin log:=log+'N'; Result:=3; end; function Seed:integer; begin log:=log+'S'; Result:=1; end; function F:integer->integer; begin log:=log+'F'; Result:=i->begin log:=log+'C'; Result:=i+1; end; end; begin var a:=ArrGen(N(),Seed(),F()); Writeln(log,' ',a); end.","NSFCC [1,2,3]\n");
    result("begin Writeln(ArrGen(3,i->SeqGen(2,j->i+j).Sum)); var s:=SeqGen(2,i->ArrGen(2,j->i+j).Sum); Writeln(s.ToArray); end.","[1,3,5]\n[1,3]\n");
    result("begin var a:=ArrGen(2,i->ReadInteger); Writeln(a); Writeln(SeqGen(2,i->ReadInteger).ToArray); end.","[10,20]\n[30,40]\n","10 20 30 40");
    for (const auto source:{
        "begin SeqGen(-1,i->i); end.","begin ArrGen(-1,i->i); end.",
        "begin SeqGen(0,1,x->x); end.","begin SeqGen(-1,1,2,(a,b)->a+b); end.",
        "begin ArrGen(0,1,x->x); end.","begin ArrGen(1,1,2,(a,b)->a+b); end.",
        "begin MatrGen(-1,0,(r,c)->r+c); end.","begin MatrGen(0,-1,(r,c)->r+c); end."}) runtime_error(source,"E_RANGE");
    for (const auto source:{
        "begin var f:integer->integer; SeqGen(0,f); end.","begin var f:integer->integer; ArrGen(0,f); end.",
        "begin var f:integer->integer; Writeln(Iterate(1,f).First); end.",
        "begin var f:integer->integer; Writeln(SeqGen(1,1,f).First); end.",
        "begin var f:(integer,integer)->integer; Writeln(SeqGen(1,1,2,f).First); end.",
        "begin Writeln(SeqGen(1,1,nil).First); end.",
        "begin Writeln(ArrGen(2,1,nil)); end.","begin Writeln(ArrGen(3,1,2,nil)); end.",
        "begin Writeln(MatrGen(1,1,default((integer,integer)->integer))); end.",
        "begin SeqWhile(1,x->x+1,nil); end.","begin SeqWhile(1,2,(a,b)->a+b,nil); end.",
        "begin Writeln(SeqWhile(1,nil,x->False).Count); end."}) runtime_error(source,"E_NIL");
    for (const auto source:{
        "begin SeqGen(1,i->i,MaxInt); end.","begin SeqGen(0,i->i,-2147483648); end.",
        "begin ArrGen(2,i->i,MaxInt); end.","begin Writeln(Iterate(MaxInt,x->x+1).Take(2).ToArray); end."}) runtime_error(source,"E_OVERFLOW");
    for (const auto source:{
        "begin SeqGen(2); end.","begin Iterate(1); end.","begin SeqWhile(1,x->x); end.",
        "begin MatrGen(2,2,x->x); end.","begin ArrGen(2,(x:int64)->x); end.",
        "begin SeqGen(2,(var x:integer)->x); end.","begin SeqGen(2,i->Writeln(i)); end.",
        "begin Iterate(1,(x:integer)->x*1.5); end.","begin SeqGen(3,1,(x:real)->Trunc(x)); end.",
        "begin SeqGen(3,1,2,(a,b)->True); end.","begin SeqWhile(1,x->x+1,x->x); end.",
        "begin SeqWhile(1,x->x+1,(x:real)->True); end."}) compile_error(source,"E_TYPE");
    for (const auto source:{"begin SeqGen(0,1,x->x); end.","begin ArrGen(1,1,2,(a,b)->a+b); end."}) {
        try { (void)run(source); require(false,"Expected bilingual generator count diagnostic"); }
        catch (const abc::Error& caught) { require(caught.code=="E_RANGE" && !caught.russian.empty() && std::string_view(caught.what()).find("count")!=std::string_view::npos,"Generator count errors include English and Russian text"); }
    }
    const auto partial=[&](std::string_view source,std::string_view code,std::string_view output) {
        auto program=abc::compile(source); std::istringstream in; std::ostringstream out;
        error([&]{abc::execute(program,in,out);},code,source);
        require(out.str()==output,"Generator failure preserves the exact callback timing");
    };
    partial("begin ArrGen(2,i->begin Write(i,' '); Result:=i; end,MaxInt); end.","E_OVERFLOW","2147483647 ");
    partial("begin SeqGen(1,i->begin Write(i); Result:=i; end,MaxInt); end.","E_OVERFLOW","");
    partial("function Seed:integer; begin Write('S'); Result:=1; end; function F:integer->integer; begin Write('F'); end; begin SeqGen(0,Seed(),F()); end.","E_RANGE","SF");
    partial("function F:integer->integer; begin Write('F'); end; function P:integer->boolean; begin Write('P'); end; begin SeqWhile(1,F(),P()); end.","E_NIL","FP");
    abc::ExecutionOptions limited; limited.instruction_limit=150;
    error([&]{(void)run("begin Writeln(Iterate(1,x->x+1).Count); end.","",limited);},"E_LIMIT");
    error([&]{(void)run("begin ArrGen(1000,i->i); end.","",limited);},"E_LIMIT");
    limited={}; limited.allocation_limit=20;
    error([&]{(void)run("begin ArrGen(100,i->i); end.","",limited);},"E_LIMIT");
    limited={}; limited.cancelled=[] { return true; };
    error([&]{(void)run("begin SeqGen(100,i->i).Count; end.","",limited);},"E_CANCELLED");
    result("begin var f:integer->integer:=x->x+1; var a:=ArrGen(2,f,g->g); Writeln(a[0](2),' ',a[1](3)); var next:Func<integer->integer,integer->integer>:=g->g; var s:=SeqGen(2,f,next).ToArray; Writeln(s[1](5)); Writeln(ArrGen(1,f,nil)[0](7)); end.","3 4\n6\n8\n");
    result("begin var a:=ArrGen(2,i->(x:integer)->i+x); Writeln(a[0](5),' ',a[1](5)); end.","5 6\n");
    result("begin Writeln(Iterate(MaxInt,x->x+1).Take(1).ToArray); Writeln(SeqGen(1,MaxInt,x->x+1).ToArray); Writeln(SeqGen(2,MaxInt,MaxInt,(a,b)->a+b).ToArray); end.","[2147483647]\n[2147483647]\n[2147483647,2147483647]\n");
    result("begin var s:=SeqGen(3,i->i); Writeln(s.First,' ',s.Last,' ',s.Count,' ',s.ElementAt(1),' ',s.Any(x->x>1),' ',s.All(x->x>=0)); end.","0 2 3 1 True True\n");
    const auto cursor_program=abc::compile("function F(i:integer):integer; begin Result:=i*2; end; begin SeqGen(2,F); end.");
    const auto opcode=std::find_if(cursor_program.code.begin(),cursor_program.code.end(),[](const auto& op){return op.op==abc::Op::generator;});
    abc::Values values{cursor_program,1000}; abc::ExecutionOptions options; int calls=0;
    const auto callback=std::make_shared<abc::Aggregate>(); callback->type=static_cast<abc::Type>(opcode->operand>>8); callback->routine=0;
    values.invoke=[&](std::size_t,std::span<const abc::Value> actual)->abc::Value { ++calls; return std::get<std::int32_t>(actual[0])*2; };
    const std::array<abc::Value,3> arguments{std::int32_t{2},callback,std::int32_t{5}};
    const auto sequence=std::get<std::shared_ptr<abc::Aggregate>>(abc::generate_values(values,opcode->type,abc::GeneratorMethod::index_sequence,arguments,options));
    auto cursor=abc::sequence_begin(values,sequence);
    require(!abc::sequence_known_length(cursor,values.location),"Generator Count cannot skip observable callbacks using known length");
    require(abc::sequence_resume(values,cursor,0,options) && std::get<std::int32_t>(abc::sequence_at(values,cursor,0,options))==10
        && abc::sequence_resume(values,cursor,0,options) && calls==1,"Repeated resume and Current reuse one generated value");
    require(abc::sequence_resume(values,cursor,1,options) && std::get<std::int32_t>(abc::sequence_at(values,cursor,1,options))==12 && calls==2,"Generated cursor advances exactly once per element");
    require(!abc::sequence_resume(values,cursor,2,options) && !abc::sequence_resume(values,cursor,2,options) && calls==2,"Finite generator completion does not call its function");
    auto independent=abc::sequence_begin(values,sequence);
    require(abc::sequence_resume(values,independent,0,options) && calls==3,"New generator cursor starts independently");
    const auto good=abc::compile("begin Writeln(SeqGen(3,i->i).ToArray); end.");
    for (const auto operand:{std::size_t{255},std::size_t{0},std::numeric_limits<std::size_t>::max()}) {
        auto bad=good; for (auto& instruction:bad.code) if (instruction.op==abc::Op::generator) instruction.operand=operand;
        error([&]{abc::verify(bad);},"E_BYTECODE");
    }
    auto bad=good;
    for (auto& instruction:bad.code) if (instruction.op==abc::Op::generator) instruction.type=abc::Type::integer;
    error([&]{abc::verify(bad);},"E_BYTECODE");
    bad=good;
    for (auto& instruction:bad.code) if (instruction.op==abc::Op::generator) instruction.operand=(instruction.operand&~std::size_t{255})|static_cast<std::size_t>(abc::GeneratorMethod::matrix);
    error([&]{abc::verify(bad);},"E_BYTECODE");
    bad=abc::compile("begin Writeln(SeqWhile(1,x->x+1,x->x<3).ToArray); end.");
    for (auto& instruction:bad.code) if (instruction.op==abc::Op::generator) instruction.operand=(instruction.operand&~std::size_t{255})|static_cast<std::size_t>(abc::GeneratorMethod::iterate_one);
    error([&]{abc::verify(bad);},"E_BYTECODE");
}

void lambda_language() {
    result("begin var f:integer->integer:=x->x+1; Writeln(f(4),' ',Seq(1,2,3).Select(x->x*2).ToArray); Writeln(Seq(1,2,3).Where(x->x>1).ToArray); end.","5 [2,4,6]\n[2,3]\n");
    result("begin var f:=(x:integer)->x+2; var g:=function(x:integer):integer -> x*3; Writeln(f(3),' ',g(3),' ',((x:integer)->x+1)(7)); end.","5 9 8\n");
    result("begin Writeln(Seq(10,20).Select((x,i)->x+i).ToArray); Writeln(Seq(1,2,3,1).TakeWhile(x->x<3).ToArray,' ',Seq(1,2,3,1).SkipWhile(x->x<3).ToArray); Writeln(Seq(1,2).Sum(x->x*2),' ',Seq(1,2).All(x->x>0)); end.","[10,21]\n[1,2] [3,1]\n6 True\n");
    result("begin Writeln(Zip(Seq(1,2),'Яx',(n,c)->IntToStr(n)+c).ToArray); Writeln(Seq(1,2).SelectMany(x->Arr(x,-x)).ToArray); end.","[1Я,2x]\n[1,-1,2,-2]\n");
    result("uses School; begin var t:=TrueTable((a,b)->a and b); Writeln(t[0,2],' ',t[3,2]); var a:=TrueTable(1,values->values[0]); Writeln(a[0,1],' ',a[1,1]); end.","False True\nFalse True\n");
    result(R"(function Make(k:integer):integer->integer;
begin Result:=x -> x+k; end;
begin var f:=Make(10); var g:=Make(20); Writeln(f(2),' ',g(3),' ',f=g); end.)","12 23 False\n");
    result(R"(function Counter:()->integer;
begin var n:=0; Result:=()->begin Inc(n); Result:=n; end; end;
begin var f:=Counter(); var alias:=f; var g:=Counter(); Writeln(f(),' ',alias(),' ',g(),' ',f=alias,' ',f=g); end.)","1 2 1 True False\n");
    result(R"(function Build(k:integer):sequence of integer;
begin Result:=Seq(1,2).Select(x->x+k); k:=20; end;
begin var s:=Build(10); Writeln(s.ToArray,' ',s.ToArray); end.)","[21,22] [21,22]\n");
    result("begin var nested:=(x:integer)->(y:integer)->x+y; var a:=nested(4); var b:=nested(10); Writeln(a(5),' ',b(5),' ',a=b); end.","9 15 False\n");
    result(R"(function Build(k:integer):integer->integer->integer;
begin Result:=x->y->k+x+y; end;
begin var f:=Build(10); var a:=f(2); var b:=f(5); Writeln(a(3),' ',b(3)); end.)","15 18\n");
    result("begin var offset:=1; var f:integer->integer:=x->x+offset; offset:=7; Writeln(f(2)); var p:procedure:=()->offset:=9; p(); Writeln(f(2)); end.","9\n11\n");
    result("begin var actions:=new List<()->integer>; for var i:=1 to 3 do begin var value:=i; actions.Add(()->value); end; foreach var f in actions do Write(f(),' '); end.","1 2 3 ");
    result("begin var factories:=new List<()->()->integer>; for var i:=1 to 3 do begin var n:=i; factories.Add(()->()->n); end; foreach var create in factories do Write(create()(),' '); end.","1 2 3 ");
    result(R"(function Build:List<()->integer>;
begin Result:=new List<()->integer>; for var i:=1 to 3 do begin var n:=i; Result.Add(()->n); end; end;
begin var a:=Build(); foreach var f in a do Write(f(),' '); end.)","1 2 3 ");
    result("begin var f:integer->integer:=x->begin var y:=x+1; if y>2 then Exit(y*2); Result:=y; end; Writeln(f(1),' ',f(2)); end.","2 6\n");
    result("begin var f:=(x:integer)->begin Result:=x+1; end; Writeln(f(2)); var g:=(x:integer)->begin Exit(x+2); end; Writeln(g(2)); end.","3\n4\n");
    result("begin var f:integer->real:=x->begin if x>0 then Result:=x else Result:=0.5; end; Writeln(f(1),' ',f(0)); end.","1 0.5\n");
    result("begin var total:=0; var p:=procedure(x:integer)->begin total:=total+x; end; p(3); p(4); var q:Action<integer>:=x->Print(x); q(total); end.","7 ");
    result("begin var p:procedure:=()->Writeln('Я'); p(); var f:()->integer:=()->7; Writeln(f()); end.","Я\n7\n");
    result("begin var f:function(var x:integer):integer:=function(var x:integer):integer->begin Inc(x); Result:=x; end; var n:=2; Writeln(f(n),' ',n); end.","3 3\n");
    result(R"(function Make(const k:integer):integer->integer;
begin Result:=x->x+k; end;
begin Writeln(Make(5)(2)); end.)","7\n");
    result(R"(type R=record n:integer; a:array of integer; end;
function Make(r:R):()->integer;
begin Result:=()->begin Inc(r.n); Inc(r.a[0]); Result:=r.n; end; end;
begin var r:R; r.n:=2; r.a:=Arr(1); var f:=Make(r); Writeln(f(),' ',f(),' ',r.n,' ',r.a[0]); end.)","3 4 2 3\n");
    result(R"(function Make:()->integer;
begin var n:=0; var f:()->integer; f:=()->begin Inc(n); if n<4 then Result:=f() else Result:=n; end; Result:=f; end;
begin var f:=Make(); Writeln(f(),' ',f()); end.)","4 5\n");
    result("type F=integer->integer; begin var a:=new F[2]((x:integer)->x+1,(x:integer)->x+2); Writeln(a[0](3),' ',a[1](3)); end.","4 5\n");
    // A closure can keep a record alive, whose function field refers back to it.
    const auto cycle=abc::compile("type R=record f:()->integer; n:integer; end; function Make:()->integer; begin var r:R; r.n:=3; r.f:=()->r.n; Result:=r.f; end; begin var f:=Make(); Assert(f()=3); end.");
    bool cycles_ok=true;
    for (int i=0;i<30;++i) {
        std::istringstream in; std::ostringstream out;
        try { abc::execute(cycle,in,out); cycles_ok=cycles_ok && out.str().empty(); }
        catch (const std::exception&) { cycles_ok=false; }
    }
    require(cycles_ok,"Cyclic closures invoke correctly across repeated VM executions and are checked by leak sanitizers");
    const auto failed_cycle=abc::compile("type R=record f:()->integer; n:integer; end; function Make:()->integer; begin var r:R; r.n:=3; r.f:=()->r.n; Result:=r.f; end; begin var f:=Make(); Assert(False); end.");
    bool cleanup_error_ok=true;
    for (int i=0;i<20;++i) {
        std::istringstream in; std::ostringstream out;
        try { abc::execute(failed_cycle,in,out); cleanup_error_ok=false; }
        catch (const abc::Error& caught) { cleanup_error_ok=cleanup_error_ok && caught.code=="E_ASSERT" && !caught.russian.empty(); }
    }
    require(cleanup_error_ok,"Cyclic captured environments are exercised through exceptional VM cleanup for leak sanitizers");

    for (const auto source:{
        "begin var f:=x->x+1; end.",
        "begin var f:integer->integer:=(x,y)->x+y; end.",
        "begin var f:integer->integer:=(x:real)->x; end.",
        "begin var f:procedure:=()->1; end.",
        "begin var f:=function()->Print(1); end.",
        "begin var f:=(x:integer)->begin Result:=Result+1; end; end.",
        "begin var f:=(x:integer)->nil; end.",
        "procedure P(var n:integer); begin var f:()->integer:=()->n; end; begin end.",
        "procedure P(out n:integer); begin var f:()->integer:=()->n; end; begin end.",
        "function Make(const n:integer):procedure; begin Result:=()->n:=3; end; begin end.",
        "begin Seq(1).Select(x->Print(x)); end.",
        "begin Seq(1).Where(x->1); end."}) compile_error(source,"E_TYPE");
    compile_error("begin var f:integer->integer:=(x,x)->x; end.","E_TYPE");
    compile_error("begin var f:=(x,x:integer)->x; end.","E_DUPLICATE");
    compile_error("begin while True do begin var f:procedure:=()->begin break; end; break; end; end.","E_SYNTAX");
    compile_error("begin for var i:=1 to 2 do begin var f:()->integer:=()->i; end; end.","E_UNSUPPORTED");
    compile_error("begin foreach var i in Seq(1) do begin var f:()->integer:=()->i; end; end.","E_UNSUPPORTED");
    try { (void)run("begin\nvar f:integer->integer:=x->1 div x;\nf(0);\nend."); require(false,"Expected lambda division error"); }
    catch (const abc::Error& caught) { require(caught.code=="E_DIV_ZERO" && caught.location.line==2 && !caught.russian.empty(),"Lambda body failure retains its source location and both languages"); }
    auto p=abc::compile("function Make(n:integer):()->integer; begin Result:=()->n; end; begin var f:=Make(2); f(); end.");
    auto invalid=p; for (auto& routine:invalid.routines) if (!routine.captures.empty()) routine.captures.push_back(routine.captures[0]);
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=p; for (auto& op:invalid.code) if (op.op==abc::Op::call_user) {op.operand=1;op.type=abc::Type::integer;break;}
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=p; for (auto& routine:invalid.routines) if (!routine.captures.empty()) routine.captures[0]=invalid.locals.size();
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=p; for (auto& op:invalid.code) if (op.op==abc::Op::call_user) {op.op=abc::Op::routine_value;op.operand=1;break;}
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=p; invalid.routines[1].locals.push_back(invalid.routines[0].locals[0]);
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    abc::ExecutionOptions options; options.call_limit=8;
    error([&]{(void)run("begin var f:()->integer; f:=()->f(); f(); end.","",options);},"E_LIMIT");
}

void library_callable_values() {
    result(R"(function DoubleIt(x:integer):integer; begin Result:=2*x; end;
function TripleIt(x:integer):integer; begin Result:=3*x; end;
begin var f:integer->integer:=DoubleIt; var s:=Seq(1,2,3).Select(f); f:=TripleIt;
Writeln(s.ToArray,' ',Select(Seq(1,2),f).ToArray); f:=nil; Writeln(s.ToArray); end.)","[2,4,6] [3,6]\n[2,4,6]\n");
    result(R"(function Map(x,i:integer):integer; begin Result:=x+i; end;
function Keep(x,i:integer):boolean; begin Result:=i<2; end;
begin var f:(integer,integer)->integer:=Map; var p:(integer,integer)->boolean:=Keep;
Writeln(Seq(10,20,30).Select(f).ToArray,' ',Where(Arr(10,20,30),p).ToArray);
Writeln(Seq(10,20,30).TakeWhile(p).ToArray,' ',Seq(10,20,30).SkipWhile(p).ToArray); end.)","[10,21,32] [10,20]\n[10,20] [30]\n");
    result(R"(function Small(x:integer):boolean; begin Result:=x<3; end;
function Twice(x:integer):integer; begin Result:=2*x; end;
begin var p:integer->boolean:=Small; var f:Func<integer,integer>:=Twice; var a:=Arr(1,2,3);
Writeln(a.Any(p),' ',a.All(p),' ',a.Count(p),' ',a.First(p),' ',a.Last(p));
Writeln(Seq(2).Single(p),' ',Seq(4).SingleOrDefault(p),' ',Seq(4).FirstOrDefault(p),' ',Seq(4).LastOrDefault(p));
Writeln(a.Sum(f),' ',Average(a,f),' ',PABCSystem.Count(a,p)); end.)","True False 2 1 2\n2 0 0 0\n12 4 2\n");
    result(R"(function Expand(x:integer):array of integer; begin Result:=Arr(x,-x); end;
function Text(x:integer):string; begin Result:='Яx'; end;
begin var f:integer->array of integer:=Expand; var t:integer->string:=Text;
Writeln(Seq(1,2).SelectMany(f).ToArray,' ',Seq(1).SelectMany(t).ToArray); end.)","[1,-1,2,-2] [Я,x]\n");
    result(R"(function Add(a,b:integer):integer; begin Result:=a+b; end;
function Add3(a,b,c:integer):integer; begin Result:=a+b+c; end;
function Add4(a,b,c,d:integer):integer; begin Result:=a+b+c+d; end;
function Add5(a,b,c,d,e:integer):integer; begin Result:=a+b+c+d+e; end;
function Text(a:integer;b:char):string; begin Result:=IntToStr(a)+b; end;
begin var f:(integer,integer)->integer:=Add; var g:Func3<integer,integer,integer,integer>:=Add3;
var h:(integer,integer,integer,integer)->integer:=Add4; var k:(integer,integer,integer,integer,integer)->integer:=Add5;
var t:(integer,char)->string:=Text; var s:=Zip(Seq(1,2),Seq(10,20),f); f:=nil;
Writeln(s.ToArray,' ',Seq(1).Zip(Seq(2),Seq(3),g).ToArray);
Writeln(Zip(Seq(1),Seq(2),Seq(3),Seq(4),h).ToArray,' ',PABCSystem.Zip(Seq(1),Seq(2),Seq(3),Seq(4),Seq(5),k).ToArray);
Writeln(Zip(Seq(1,2),'Яx',t).ToArray,' ',s.ToArray); end.)","[11,22] [6]\n[10] [15]\n[1Я,2x] [11,22]\n");
    result(R"(type F=integer->integer; Box=record f:F; end;
function Twice(x:integer):integer; begin Result:=2*x; end;
function Triple(x:integer):integer; begin Result:=3*x; end;
function Factory:F; begin Write('F'); Result:=Twice; end;
function Source:sequence of integer; begin Write('S'); Result:=Seq(1,2); end;
begin var b:Box; b.f:=Twice; var s:=Source().Select(Factory()); Write('|');
var fromfield:=Seq(3).Select(b.f); b.f:=Triple; var a:=Arr(Twice); var fromarray:=Seq(4).Select(a[0]); a[0]:=Triple;
Writeln(s.ToArray,' ',fromfield.ToArray,' ',fromarray.ToArray); end.)","SF|[2,4] [6] [8]\n");
    result(R"(type F=(integer,integer)->integer;
function Add(a,b:integer):integer; begin Result:=a+b; end;
function SourceA:sequence of integer; begin Write('A'); Result:=Seq(1); end;
function SourceB:sequence of integer; begin Write('B'); Result:=Seq(2); end;
function Factory:F; begin Write('F'); Result:=Add; end;
begin var s:=Zip(SourceA(),SourceB(),Factory()); Writeln('|',s.ToArray); end.)","ABF|[3]\n");
    result(R"(type F=integer->integer; var chosen:F;
function Triple(x:integer):integer; begin Result:=3*x; end;
function Map(x:integer):integer; begin chosen:=Triple; Result:=2*x; end;
begin chosen:=Map; var s:=Seq(1,2).Select(chosen); Writeln(s.ToArray,' ',s.ToArray,' ',Seq(3).Select(chosen).ToArray); end.)","[2,4] [2,4] [9]\n");
    result(R"(uses School; type F=(boolean,boolean)->boolean; var chosen:F;
function Both(a,b:boolean):boolean; begin Result:=a and b; end;
function Neither(a,b:boolean):boolean; begin Result:=not(a or b); end;
function Map(a,b:boolean):boolean; begin chosen:=Neither; Result:=a and b; end;
function General(a:array of boolean):boolean; begin Result:=Length(a)=0; end;
begin chosen:=Map; var table:=TrueTable(chosen); Writeln(table[0,2],' ',table[3,2]);
var f:(array of boolean)->boolean:=General; var t:=School.TrueTable(0,f); Writeln(t[0,0]); end.)","False True\nTrue\n");
    result(R"(uses School; type F=(array of boolean)->boolean;
function General(a:array of boolean):boolean; begin Result:=a[0]; end;
function Count:integer; begin Write('N'); Result:=1; end;
function Factory:F; begin Write('F'); Result:=General; end;
begin var t:=TrueTable(Count(),Factory()); Writeln('|',t[0,1],' ',t[1,1]); end.)","NF|False True\n");
    result(R"(var f:integer->integer;
function Inner(x:integer):integer; begin Result:=x+1; end;
function Outer(x:integer):integer; begin var g:integer->integer:=Inner; Result:=Seq(x).Select(g).First; end;
begin f:=Outer; Writeln(Seq(1,2).Select(f).ToArray); end.)","[2,3]\n");
    result("begin var f:(integer,integer)->integer; var s:=Zip(Seq(1),Seq(2),f); Writeln(s.Take(0).Count); end.","0\n");
    for (const auto source:{
        "begin var f:integer->integer; Seq(1).Select(f); end.",
        "begin var f:integer->array of integer; Seq(1).SelectMany(f); end.",
        "begin var f:integer->boolean; Seq(1).Where(f); end.",
        "begin var f:integer->boolean; Seq(1).TakeWhile(f); end.",
        "begin var f:integer->boolean; Seq(1).SkipWhile(f); end.",
        "begin var f:integer->boolean; var a:=new integer[0]; a.Any(f); end.",
        "begin var f:(integer,integer)->integer; var a:=new integer[0]; Zip(a,a,f).Count; end.",
        "uses School; begin var f:(boolean,boolean)->boolean; TrueTable(f); end."}) runtime_error(source,"E_NIL");
    for (const auto source:{
        "begin var f:real->integer; Seq(1).Select(f); end.",
        "begin var f:integer->integer; Seq(1).Where(f); end.",
        "begin var f:integer->integer; Seq(1).SelectMany(f); end.",
        "begin var f:integer->boolean; Zip(Seq(1),Seq(1),f); end.",
        "begin var f:(integer,real)->integer; Zip(Seq(1),Seq(1),f); end.",
        "begin var f:function(var x:integer):integer; Seq(1).Select(f); end.",
        "begin var f:(integer,integer)->integer; Seq(1).Sum(f); end.",
        "begin var f:integer->real; Seq(1).All(f); end.",
        "uses School; begin var f:integer->boolean; TrueTable(f); end.",
        "uses School; begin var f:boolean->boolean; TrueTable(1,f); end.",
        "begin var n:=1; Seq(1).Select(n); end."}) compile_error(source,"E_TYPE");
    try { (void)run("begin\nvar f:integer->boolean;\nSeq(1).Where(f);\nend."); require(false,"Expected nil callback"); }
    catch (const abc::Error& caught) { require(caught.code=="E_NIL" && caught.location.line==3 && !caught.russian.empty(),"Nil library callback retains call location and both languages"); }
    result(R"(type R=record n:integer; a:array of integer; end;
function Change(r:R):integer; begin r.n:=99; Inc(r.a[0]); Result:=r.n; end;
begin var r:R; r.n:=5; r.a:=Arr(1); var f:R->integer:=Change;
Writeln(Seq(r).Select(f).ToArray,' ',r.n,' ',r.a[0]); end.)","[99] 5 2\n");
    runtime_error("var a:List<integer>; function Change(x:integer):integer; begin a.Add(9); Result:=x; end; begin a:=new List<integer>; a.Add(1); var f:integer->integer:=Change; a.Select(f).ToArray; end.","E_MODIFIED");
    try { (void)run("function Bad(x:integer):integer;\nbegin\nResult:=1 div x;\nend;\nbegin var f:integer->integer:=Bad; Seq(0).Select(f).Count; end."); require(false,"Expected callback body failure"); }
    catch (const abc::Error& caught) { require(caught.code=="E_DIV_ZERO" && caught.location.line==3 && !caught.russian.empty(),"Stored callback failure retains body source location and both languages"); }
    auto p=abc::compile("function F(x:integer):integer; begin Result:=x; end; begin var f:integer->integer:=F; Seq(1).Select(f).Count; end.");
    auto invalid=p; for (auto& op:invalid.code) if (op.op==abc::Op::sequence_select_value) op.operand=(op.operand&~std::size_t{65535})|static_cast<std::size_t>(abc::Type::integer);
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=p; for (auto& op:invalid.code) if (op.op==abc::Op::sequence_select_value) op.op=abc::Op::sequence_where_value;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=p; for (auto& op:invalid.code) if (op.op==abc::Op::sequence_select_value) op.operand=std::numeric_limits<std::size_t>::max();
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    p=abc::compile("function F(a,b:integer):integer; begin Result:=a+b; end; begin var f:(integer,integer)->integer:=F; Zip(Seq(1),Seq(2),f).Count; end.");
    invalid=p; for (auto& op:invalid.code) if (op.op==abc::Op::sequence_zip_value) op.operand|=std::size_t{4}<<16;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=p; for (auto& op:invalid.code) if (op.op==abc::Op::sequence_zip_value) op.operand=(op.operand&~std::size_t{65535})|static_cast<std::size_t>(abc::Type::string);
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    p=abc::compile("function F(x:integer):boolean; begin Result:=True; end; begin var f:integer->boolean:=F; Seq(1).Any(f); end.");
    invalid=p; for (auto& op:invalid.code) if (op.op==abc::Op::sequence_predicate_value) op.operand|=std::size_t{99}<<16;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    abc::ExecutionOptions options; options.instruction_limit=80;
    error([&]{(void)run("function F(x:integer):integer; begin while True do Inc(x); Result:=x; end; begin var f:integer->integer:=F; Seq(1).Select(f).Count; end.","",options);},"E_LIMIT");
    options={}; options.call_limit=8;
    error([&]{(void)run("var f:integer->integer; function Again(x:integer):integer; begin Result:=Seq(x).Select(f).First; end; begin f:=Again; Seq(1).Select(f).Count; end.","",options);},"E_LIMIT");
}

void short_callable_types() {
    result(R"(type F=integer->integer; P=integer->(); Z=()->integer; Tick=()->();
var total:integer;
function Twice(x:integer):integer; begin Result:=2*x; end;
function Seven:integer; begin Result:=7; end;
procedure Save(x:integer); begin total:=x; end;
procedure AddOne; begin Inc(total); end;
begin var f:F:=Twice; var p:P:=Save; var z:Z:=Seven; var t:Tick:=AddOne;
p(f(z())); t; Writeln(total,' ',f=Twice,' ',default(integer->integer)=nil);
end.)","15 False True\n");
    result(R"(type Pair=(integer,real)->real; TextMap=string → string;
function Add(x:integer;y:real):real; begin Result:=x+y; end;
function Echo(s:string):string; begin Result:=s+s; end;
begin var f:Pair:=Add; var g:TextMap:=Echo; Writeln(f(2,0.5),' ',g('Я')); end.)","2.5 ЯЯ\n");
    result(R"(type F=integer->integer; Factory=integer->integer->integer;
function Twice(x:integer):integer; begin Result:=2*x; end;
function Make(n:integer):F; begin Result:=Twice; end;
function Apply(f:F):integer; begin Result:=f(4); end;
begin var m:Factory:=Make; var apply:(integer->integer)->integer:=Apply;
Writeln(m(99)(3),' ',apply(Twice)); var f:(integer)->integer:=Twice; Writeln(f(5));
end.)","6 8\n10\n");
    result(R"(type SumArray=(array of integer)->integer; SumList=List<integer>->integer;
function A(values:array of integer):integer; begin Result:=values.Sum; end;
function L(values:List<integer>):integer; begin Result:=values.Sum; end;
begin var a:SumArray:=A; var l:SumList:=L; var values:=new List<integer>; values.Add(7);
Writeln(a(Arr(1,2,3)),' ',l(values)); var callbacks:array of integer->integer; Writeln(callbacks=nil); end.)","6 7\nTrue\n");
    result(R"(function Twice(x:integer):integer; begin Result:=2*x; end;
begin var f:Func<integer,integer>:=Twice; var g:integer→integer:=f;
var a:=new List<integer->integer>; a.Add(g); Writeln(a[0](4)); end.)","8\n");
    result(R"(type R=record next:integer->integer; end;
function Twice(x:integer):integer; begin Result:=2*x; end;
begin var r:R; r.next:=Twice; var pair:(integer,integer):=(2,3); Writeln(r.next(pair[0])); end.)","4\n");
    std::string parameters,types,arguments;
    for (int n=0;n<16;++n) { if (n) {parameters+=',';types+=',';arguments+=',';} parameters+=static_cast<char>('a'+n);types+="integer";arguments+=std::to_string(n+1); }
    result("function Total("+parameters+":integer):integer; begin Result:=a+p; end; begin var f:("+types+")->integer:=Total; Writeln(f("+arguments+")); end.","17\n");
    compile_error("begin var f:("+types+",integer)->integer; end.","E_SYNTAX");
    for (const auto source:{
        "function Bad(x:real):integer; begin Result:=0; end; begin var f:integer->integer:=Bad; end.",
        "procedure P(x:integer); begin end; begin var f:integer->integer:=P; end.",
        "begin var f:()->(); var n:=f(); end.",
        "begin var f:(integer,real)->integer; f(1); end.",
        "begin var f:integer->integer; f('bad'); end."}) compile_error(source,"E_TYPE");
    compile_error("begin var f:integer->Missing; end.","E_UNSUPPORTED");
    compile_error("begin var f:()->; end.","E_SYNTAX");
    compile_error("begin var f:(); end.","E_SYNTAX");
    compile_error("begin var f:integer - > integer; end.","E_SYNTAX");
    compile_error("begin var f:record x:integer; end->integer; end.","E_SYNTAX");
    runtime_error("begin var f:integer→integer; f(1); end.","E_NIL");
    try { (void)abc::compile("begin var f:integer → Unknown; end."); require(false,"Expected unknown arrow result type"); }
    catch (const abc::Error& caught) { require(caught.code=="E_UNSUPPORTED" && caught.location.column==23 && !caught.russian.empty(),"Unicode arrow counts one UTF-16 source column and retains bilingual diagnostics"); }
    auto p=abc::compile("begin var a:integer->integer; var b:Func<integer,integer>; var c:function(x:integer):integer; end.");
    require(p.locals[0].type==p.locals[1].type && p.locals[1].type==p.locals[2].type,"Short, classic and Func forms share one concrete signature");
}

void named_callable_values() {
    result(R"(type F=function(x:integer):integer; P=procedure(var x:integer);
function Twice(x:integer):integer; begin Result:=2*x; end;
procedure Add(var x:integer); begin x:=x+3; end;
function Apply(f:F;x:integer):integer; begin Result:=f(x); end;
function Make:F; begin Result:=Twice; end;
begin var f:F:=Twice; var g:=Twice; var p:P:=Add; var n:=4; p(n);
Writeln(f(n),' ',g(5),' ',Apply(Twice,6),' ',Make()(8),' ',f.Invoke(9));
var a:=Arr(Twice,Twice); Writeln(a[0](10),' ',a[0]=a[1],' ',f=g);
end.)","14 10 12 16 18\n20 False False\n");
    result(R"(type F=function:integer; P=procedure;
var count:integer;
function Next:integer; begin Inc(count); Result:=count; end;
procedure Tick; begin Inc(count); end;
procedure Use(f:F;p:P); begin Writeln(f()); p; end;
begin var f:F:=Next; var p:P:=Tick; Writeln(count); Use(Next,Tick);
var n:integer:=f; Writeln(n,' ',count); var g:F:=f; Writeln(f=g,' ',f=nil,' ',nil<>p); Assert(EqualityComparer<F>.Default.Equals(f,Next));
end.)","0\n1\n3 3\nTrue False True\n");
    result(R"(type F=function(x:integer):integer; Box=record f:F; end;
function IncOne(x:integer):integer; begin Result:=x+1; end;
function Apply(f:F):F; begin Result:=f; end;
begin var b:Box; b.f:=IncOne; var c:=b; Writeln(c.f(2),' ',Apply(b.f)(3));
var a:=new List<F>; a.Add(IncOne); Writeln(a[0](4));
b.f:=nil; Writeln(c.f(5),' ',b.f=nil);
end.)","3 4\n5\n6 True\n");
    result(R"(type F=function(params a:array of integer):integer;
function Total(params a:array of integer):integer; begin Result:=a.Sum; end;
begin var f:F:=Total; Writeln(f(),' ',f(1,2,3),' ',f(Arr(4,5)));
end.)","0 6 9\n");
    result(R"(function Same(const n:integer):integer; begin Result:=n; end;
procedure Change(out n:integer); begin n:=9; end;
begin var f:function(const x:integer):integer:=Same;
var p:procedure(out n:integer):=Change; var n:=2; p(n); Writeln(f(n));
end.)","9\n");
    result(R"(function Twice(x:integer):integer; begin Result:=2*x; end;
var recurse:function(x:integer):integer;
function Factorial(n:integer):integer; begin if n<2 then Result:=1 else Result:=n*recurse(n-1); end;
begin var f:Func<integer,integer>:=Twice; var g:IntFunc:=f; var h:System.Func<integer,integer>:=g;
Writeln(h(7)); recurse:=Factorial; Writeln(recurse(6));
end.)","14\n720\n");
    result(R"(var n:integer;
procedure SetN(x:integer); begin n:=x; end;
function Pos(x:integer):boolean; begin Result:=x>0; end;
function Seven:integer; begin Result:=7; end;
begin var p:Action<integer>:=SetN; p(3); var f:Predicate<integer>:=Pos;
var z:Func0<integer>:=Seven; Writeln(n,' ',f(-1),' ',z());
end.)","3 False 7\n");
    result(R"(type F=function(x:integer):integer;
var selected:F;
function A(x:integer):integer; begin Result:=10+x; end;
function B(x:integer):integer; begin Result:=100+x; end;
function Argument:integer; begin selected:=B; Result:=1; end;
begin selected:=A; Writeln(selected(Argument),' ',selected(2)); end.)","11 102\n");
    result(R"(function Twice(x:integer):integer; begin Result:=2*x; end;
procedure SetF(var f:Func<integer,integer>); begin f:=Twice; end;
begin var f:Func<integer,integer>; SetF(f); Writeln(f(8)); end.)","16\n");
    result("function Twice(x:integer):integer; begin Result:=2*x; end; procedure P; begin Write(1); end; begin var f:=new Func<integer,integer>(Twice); var p:System.Action:=P; Writeln(f(3)); p(); end.","6\n1");
    result("type F=function:integer; function Seven:integer; begin Result:=7; end; procedure Use(f:F:=Seven); begin Writeln(f()); end; begin var a:=new F[2](Seven,Seven); var l:=new List<F>; l.Add(Seven); Writeln(a[0](),' ',l[0]()); Use; end.","7 7\n7\n");
    result("type F=System.Func<integer,integer,integer>; IntFunc=integer; function Add(x,y:integer):integer; begin Result:=x+y; end; begin var f:F:=Add; var n:IntFunc:=7; Writeln(f(n,3)); end.","10\n");
    result("begin var f:function:integer; var p:procedure; Writeln(f=nil,' ',nil=p,' ',f=default(function:integer)); end.","True True True\n");
    for (const auto source:{
        "function F(x:integer):integer; begin Result:=x; end; begin var p:procedure(x:integer):=F; end.",
        "function F(x:int64):integer; begin Result:=0; end; begin var f:Func<integer,integer>:=F; end.",
        "function F(var x:integer):integer; begin Result:=x; end; begin var f:Func<integer,integer>:=F; end.",
        "begin var f:Func<integer,integer>; f(); end.",
        "begin var f:Func<integer,integer>; f(1,2); end.",
        "begin var f:Func<integer,integer>; f('ab'); end.",
        "begin var f:function(var x:integer):integer; f(1); end.",
        "begin var f:function(var x:integer):integer; const n=1; f(n); end.",
        "begin var f:function(params x:integer):integer; end.",
        "begin var f:Func<integer>; end.",
        "begin var f:=new Func<integer,integer>(); end.",
        "begin var f:Action<integer,integer>; end.",
        "begin var f:Predicate2<integer>; end.",
        "begin var f:procedure; var x:=f(); end.",
        "begin var n:=1; n(); end.",
        "type R=record x:integer; end; begin var r:R; r.x(); end."}) compile_error(source,"E_TYPE");
    runtime_error("begin var f:function(x:integer):integer; f(1); end.","E_NIL");
    runtime_error("begin var p:procedure; p; end.","E_NIL");
    runtime_error("type F=function(x:integer):integer; begin var a:=new F[1]; a[0](1); end.","E_NIL");
    try { (void)run("begin\nvar f:function:integer;\nf();\nend."); require(false,"Expected nil callable failure"); }
    catch (const abc::Error& caught) { require(caught.code=="E_NIL" && caught.location.line==3 && !caught.russian.empty(),"Nil callable error retains source position and both languages"); }
    abc::ExecutionOptions options; options.call_limit=8;
    error([&]{(void)run("var f:Func<integer,integer>; function Again(n:integer):integer; begin Result:=f(n); end; begin f:=Again; f(0); end.","",options);},"E_LIMIT");
    auto p=abc::compile("function F(x:integer):integer; begin Result:=x; end; begin var f:=F; f(1); end.");
    require(p.types.size()==1 && p.types[0].kind==abc::CompoundKind::callable && p.types[0].element==abc::Type::integer && p.types[0].parameters[0].type==abc::Type::integer,"Callable signature is fully known before execution");
    auto invalid=p; for (auto& instruction:invalid.code) if (instruction.op==abc::Op::routine_value) instruction.operand=invalid.routines.size();
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=p; invalid.types[0].parameters[0].type=abc::Type::real;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=p; for (auto& instruction:invalid.code) if (instruction.op==abc::Op::call_value) instruction.operand=1;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=p; invalid.types[0].parameters[0].by_reference=true;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=p; invalid.types[0].parameters[0].type=abc::Type::first_compound;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
}

void big_integer_library() {
    result("begin var a:BigInteger:=123456789012345678901234567890bi; Writeln(a+10,' ',a*2); Writeln((-11bi) div 2,' ',(-11bi) mod 2,' ',1bi/2,' ',5bi/2bi); Writeln((1bi shl 80) shr 76,' ',(-9bi) shr 1,' ',not 0bi); end.","123456789012345678901234567900 246913578024691357802469135780\n-5 -1 0.5 2\n16 -5 -1\n");
    result("begin var n:BigInteger:=1; for var i:=2 to 100 do n:=n*i; Writeln(n); var a:=BigInteger.Parse(' +000123 '); Writeln(a,' ',new BigInteger(-1.9),' ',BigInteger.Create(MaxUInt64)); end.","93326215443944152681699238856266700490715968264381621468592963895217599993229915608941463976156518286253697920827223758251185210916864000000000000000000000000\n123 -1 18446744073709551615\n");
    result("begin Writeln(BigInteger.Zero.IsZero,' ',BigInteger.One.IsOne,' ',BigInteger.MinusOne.Sign,' ',(42bi).IsEven); var a:BigInteger; Writeln(a,' ',new BigInteger()); Writeln(BigInteger.Abs(-7),' ',BigInteger.Pow(2,100),' ',GCD(MaxUInt64,1)); Writeln(LCM(-4bi,6bi),' ',ISqrt(15241578750190521bi),' ',Sqr(123456789bi)); end.","True True -1 True\n0 0\n7 1267650600228229401496703205376 1\n12 123456789 15241578750190521\n");
    result("begin var a:BigInteger:=17; Writeln(BigInteger.TryParse('bad',a),' ',a); Writeln(BigInteger.TryParse(nil,a),' ',a); Writeln(BigInteger.TryParse('-42',a),' ',a); var s:string; Str(a,s); Writeln(s); var code:integer; Val('x',a,code); Writeln(a,' ',code); Writeln('12345678901234567890'.ToBigInteger); end.","False 0\nFalse 0\nTrue -42\n-42\n0 1\n12345678901234567890\n");
    result("begin var a:=new List<BigInteger>; a.Add(1bi shl 80); a.Add(-2bi); Writeln(a.Contains(1208925819614629174706176bi),' ',a); var b:=Arr(1bi,MaxUInt64,-7); Sort(b); Writeln(b); Writeln((123bi,'ab')); Writeln(FormatValue(42bi,4)); end.","True [1208925819614629174706176,-2]\n[-7,1,18446744073709551615]\n(123,ab)\n  42\n");
    result("begin Writeln(int64(-9223372036854775808bi),' ',uint64(18446744073709551615bi),' ',word(65535bi),' ',char(1071bi)); Writeln(real(9007199254740995bi)=9007199254740994.0,' ',real(MaxUInt64)=18446744073709551616.0); var r:real:=Power(2,3); Writeln(r); end.","-9223372036854775808 18446744073709551615 65535 Я\nTrue True\n8\n");
    result("begin var a:BigInteger:=7; Writeln(TryRead(a),' ',a); Writeln(TryRead(a),' ',a); Writeln(ReadBigInteger); end.","False 7\nTrue 12345678901234567890\n-42\n","bad 12345678901234567890 -42");
    result("begin var a:BigInteger; Readln(a); Writeln(a); end.","123456789012345678901234567890\n","123456789012345678901234567890\n");
    result("function R:real; begin Write('R'); Result:=1; end; begin Writeln((4bi)/R); end.","R4\n");
    const auto program=abc::compile("function R:real; begin Write('R'); Result:=1; end; begin Writeln((1bi shl 2000)/R); end.");
    std::istringstream input; std::ostringstream output;
    error([&]{abc::execute(program,input,output);},"E_OVERFLOW");
    require(output.str()=="R","BigInteger mixed division converts inside the operator after both arguments evaluate");
    for (const auto source:{"begin var a:integer:=1bi; end.","begin var a:BigInteger:=1.5; end.","begin BigInteger(True); end.",
        "begin BigInteger('ab'); end.","begin var a:real:=1bi; end.","begin BigInteger.One(); end.",
        "begin var a:=1bi; a.IsEven(); end.","begin var a:=0; BigInteger.TryParse('1',a); end."}) compile_error(source,"E_TYPE");
    compile_error("begin var a:=1.5bi; end.","E_SYNTAX");
    for (const auto source:{"begin integer(2147483648bi); end.","begin uint64(-1bi); end.","begin char(65536bi); end.",
        "begin real(1bi shl 2000); end."}) runtime_error(source,"E_OVERFLOW");
    runtime_error("begin Writeln(1bi div 0); end.","E_DIV_ZERO");
    runtime_error("begin Power(2bi,-1); end.","E_RANGE");
    runtime_error("begin BigInteger.Parse('17x'); end.","E_FORMAT");
    runtime_error("begin BigInteger.Parse(nil); end.","E_NIL");
    runtime_error("begin Writeln(1bi shl 65536); end.","E_LIMIT");
    auto invalid=abc::compile("begin var a:=1bi+2bi; end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::add) instruction.type=abc::Type::int64;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    abc::ExecutionOptions options; options.allocation_limit=1;
    error([&]{(void)run("begin Writeln(1bi shl 100); end.","",options);},"E_LIMIT");
    options={}; options.instruction_limit=100;
    error([&]{(void)run("begin var a:=1bi shl 1000; Writeln(a*a); end.","",options);},"E_LIMIT");
    options={}; std::size_t polls=0; options.cancelled=[&]{return ++polls>20;};
    error([&]{(void)run("begin BigInteger.Parse(StringOfChar('0',10000)+'1'); end.","",options);},"E_CANCELLED");
}

void school_swap_substrings() {
    result("uses School; begin var s:string:='cat dog cat'; SwapSubstr(s,'cat','dog'); Writeln(s); School.SwapSubstr(s,'cat','dog'); Writeln(s); s.SwapSubstr('cat','dog'); Writeln(s); end.","dog cat dog\ncat dog cat\ndog cat dog\n");
    result("uses School; begin var s:string:='aaa aa'; SwapSubstr(s,'aa','a'); Writeln(s); s:='aaa aa'; SwapSubstr(s,'a','aa'); Writeln(s); end.","aaa a\naaaaaa aaaa\n");
    result("uses School; begin var s:string:='a'; SwapSubstr(s,'','a'); Writeln(s); s:='a'; SwapSubstr(s,'a',''); Writeln(s); s:=''; SwapSubstr(s,'','x'); Writeln(s.Length); end.","aaa\na\n0\n");
    result("uses School; begin var s:string:='Яя Я'; SwapSubstr(s,'Я','я'); Writeln(s); s:='a'#0'b'; SwapSubstr(s,#0,'b'); Writeln(Ord(s[2]),' ',Ord(s[3])); s:=#55356#57101; SwapSubstr(s,#55356,#57101); Writeln(Ord(s[1]),' ',Ord(s[2])); end.","яЯ я\n98 0\n57101 55356\n");
    result("uses School; begin var s:string:='abc'; SwapSubstr(s,'missing',nil); SwapSubstr(s,'missing','missing'); Writeln(s); SwapSubstr(s,'a','missing'); Writeln(s); s:='a.b z'; SwapSubstr(s,'a.b','z'); Writeln(s); end.","abc\nabc\nz a.b\n");
    result("uses School; var a:array of string; function Index:integer; begin Write('I'); Result:=0; end; function First:string; begin Write('F'); a[0]:='ab'; Result:='a'; end; function Second:string; begin Write('S'); Result:='b'; end; begin a:=Arr('old'); SwapSubstr(a[Index],First,Second); Writeln('|',a[0]); end.","IFS|ba\n");
    result("uses School; function Side:string; begin Write('S'); Result:='b'; end; begin var s:string:='abc'; SwapSubstr(s,'missing',Side); Writeln(s); end.","Sabc\n");
    result("uses School; begin var a:=new List<string>; a.Add('abc'); foreach var s in a do a[0].SwapSubstr('missing','a'); Writeln(a); end.","[abc]\n");
    result("uses School; begin var s:string:='a^ b^'; SwapSubstr(s,'a^','b^'); Writeln(s); for var i:=1 to 500 do SwapSubstr(s,'a^','b^'); Writeln(s); end.","a^ b^\na^ b^\n");
    runtime_error("uses School; begin var s:string:='a'; SwapSubstr(s,'a','a'); end.","E_KEY");
    runtime_error("uses School; begin var s:string:=''; SwapSubstr(s,'',''); end.","E_KEY");
    runtime_error("uses School; begin var s:string:='a.b acb z'; SwapSubstr(s,'a.b','z'); end.","E_KEY");
    runtime_error("uses School; begin var s:string:='[x'; SwapSubstr(s,'[','x'); end.","E_REGEX");
    for (const auto source:{"uses School; begin var s:string:=nil; SwapSubstr(s,'a','b'); end.",
        "uses School; begin var s:string:='ab'; SwapSubstr(s,nil,'b'); end.",
        "uses School; begin var s:string:='ab'; SwapSubstr(s,'a',nil); end."}) runtime_error(source,"E_NIL");
    runtime_error("uses School; begin var a:=new List<string>; a.Add('ab'); foreach var s in a do SwapSubstr(a[0],'a','b'); end.","E_MODIFIED");
    runtime_error("uses School; begin var a:=new List<string>; a.Add('a^ b^'); foreach var s in a do SwapSubstr(a[0],'a^','b^'); end.","E_MODIFIED");
    for (const auto source:{"uses School; begin SwapSubstr('ab','a','b'); end.",
        "uses School; begin Writeln(('ab').SwapSubstr('a','b')); end.","uses School; begin var s:string:='ab'; s.SwapSubstr('a'); end.",
        "uses School; begin var s:string:='ab'; SwapSubstr(s,'a',True); end.",
        "uses School; begin foreach var s in Arr('ab') do s.SwapSubstr('a','b'); end."}) compile_error(source,"E_TYPE");
    compile_error("begin var s:string:='ab'; SwapSubstr(s,'a','b'); end.","E_NAME");
    auto invalid=abc::compile("uses School; begin var s:string:='ab'; SwapSubstr(s,'a','b'); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::swap_substrings) instruction.operand=1;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("uses School; begin var s:string:='ab'; SwapSubstr(s,'a','b'); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::swap_substrings) instruction.type=abc::Type::integer;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    abc::ExecutionOptions options; options.allocation_limit=100;
    error([&]{(void)run("uses School; begin var s:string:='ab'; SwapSubstr(s,'a','b'); end.","",options);},"E_LIMIT");
    options={}; options.instruction_limit=2000;
    error([&]{(void)run("uses School; begin var s:string:='(a+)+$ '+StringOfChar('a',100)+'! Z'; SwapSubstr(s,'(a+)+$','Z'); end.","",options);},"E_LIMIT");
    options={}; std::size_t polls=0; options.cancelled=[&]{return ++polls>12;};
    error([&]{(void)run("uses School; begin var s:string:='(a+)+$ '+StringOfChar('a',100)+'! Z'; SwapSubstr(s,'(a+)+$','Z'); end.","",options);},"E_CANCELLED");
    try { (void)run("uses School; begin\nvar s:string:='[x';\nSwapSubstr(s,'[','x'); end."); require(false,"Expected regex error"); }
    catch (const abc::Error& caught) { require(caught.code=="E_REGEX" && caught.location.line==3 && std::string_view(caught.what())=="Invalid regular expression" && caught.russian=="Некорректное регулярное выражение","Regex diagnostic retains location and both languages"); }
    abc::Program empty; abc::Values values{empty,1'048'576};
    auto receiver=values.cell(abc::Type::string,std::u16string{u"a.b acb z"});
    error([&]{abc::school_swap_substr(values,receiver,std::u16string{u"a.b"},std::u16string{u"z"},{});},"E_KEY");
    require(abc::string_text(receiver->value)==u"a.b acb z","SwapSubstr writes only after all matches succeed");
    receiver->value=std::u16string{u"[x"};
    error([&]{abc::school_swap_substr(values,receiver,std::u16string{u"["},std::u16string{u"x"},{});},"E_REGEX");
    require(abc::string_text(receiver->value)==u"[x","Regex compilation failure leaves the receiver unchanged");
    receiver->value=std::u16string{u"ab"};
    const auto remaining=values.remaining;
    for (unsigned i=0;i<1000;++i) abc::school_swap_substr(values,receiver,std::u16string{u"a"},std::u16string{u"b"},{});
    require(abc::string_text(receiver->value)==u"ab" && values.remaining==remaining,"Regex temporary buffers do not cumulatively consume the value budget");
    receiver->value=std::u16string(10'000,u'a');
    error([&]{abc::school_swap_substr(values,receiver,std::u16string{},std::u16string(10'000,u'a'),{});},"E_LIMIT");
    std::vector<std::string> texts{""};
    for (unsigned length=1;length<=4;++length) for (unsigned bits=0;bits<(1U<<length);++bits) {
        std::string text;
        for (unsigned i=0;i<length;++i) text+=((bits>>i)&1U) ? 'b' : 'a';
        texts.push_back(std::move(text));
    }
    const std::vector<std::string> keys{"","a","b","aa","ab","ba","bb"};
    const auto array=[](const std::vector<std::string>& items) {
        std::string source="Arr(";
        for (const auto& item:items) { if (source!="Arr(") source+=","; source+="'"+item+"'+''"; }
        return source+")";
    };
    std::string expected;
    for (const auto& text:texts) for (const auto& first:keys) for (const auto& second:keys) {
        if (first==second) continue;
        if (text.find(first)==std::string::npos || text.find(second)==std::string::npos) { expected+=text+'\n'; continue; }
        std::string swapped;
        for (std::size_t i=0;i<=text.size();) {
            const auto tail=std::string_view(text).substr(i);
            const auto* key=tail.starts_with(first) ? &first : tail.starts_with(second) ? &second : nullptr;
            if (key) {
                swapped+=(key==&first ? second : first);
                if (!key->empty()) { i+=key->size(); continue; }
            }
            if (i==text.size()) break;
            swapped+=text[i++];
        }
        expected+=swapped+'\n';
    }
    result("uses School; begin var texts:="+array(texts)+"; var keys:="+array(keys)+"; foreach var text in texts do foreach var first in keys do foreach var second in keys do if first<>second then begin var s:string:=text; SwapSubstr(s,first,second); Writeln(s); end; end.",expected);
}

void regex_search_library() {
    result("begin Writeln(IsMatch('abc123','[0-9]+'),' ',Regex.IsMatch('abc','[0-9]+'),' ',PABCSystem.IsMatch('abc','^a')); Writeln('abc123'.MatchValue('[0-9]+'),' ',MatchValue('abc','x').Length); Writeln('Яя'.IsMatch('^Я'),' ',PABCSystem.MatchValue('a123b456','[0-9]+')); end.","True False True\n123 0\nTrue 123\n");
    result("begin Writeln(IsMatch('',''),' ',IsMatch('abc',''),' ',MatchValue('abc','').Length); Writeln(MatchValue('aaab','a+'),' ',MatchValue('ab','(a|ab)')); Writeln(IsMatch('Я','\\p{L}'),' ',IsMatch('١','\\d')); end.","True True 0\naaa a\nTrue True\n");
    result("begin Writeln(IsMatch('A','(?i)a'),' ',IsMatch('a'#13'b','a.b'),' ',IsMatch('a'#10'b','a.b')); Writeln(MatchValue('a'#0'b',#0).Length,' ',Ord(MatchValue(#55356#57101,'.')[1])); end.","True True False\n1 55356\n");
    result("var order:string; function Text:string; begin order:=order+'T'; Result:='abc123'; end; function Pattern:string; begin order:=order+'P'; Result:='[0-9]+'; end; begin Writeln(Text().MatchValue(Pattern()),' ',order); end.","123 TP\n");
    result("function IsMatch(s,p:string):boolean; begin Result:=False; end; begin Writeln(IsMatch('a','a'),' ',PABCSystem.IsMatch('a','a'),' ',Regex.IsMatch('a','a')); end.","False True True\n");
    result("type R=record IsMatch:integer; end; begin var Regex:R; Regex.IsMatch:=7; Writeln(Regex.IsMatch); end.","7\n");
    for (const auto source:{"begin IsMatch(nil,'a'); end.","begin MatchValue('abc',nil); end.",
        "begin var s:string:=nil; Writeln(s.IsMatch('a')); end.","begin var s:string:=nil; Writeln(s.MatchValue('a')); end."}) runtime_error(source,"E_NIL");
    for (const auto source:{"begin IsMatch('abc','['); end.","begin MatchValue('abc','['); end.",
        "begin IsMatch(nil,'['); end.","begin MatchValue(nil,'['); end.","begin IsMatch('abc','(*UTF)a'); end."}) runtime_error(source,"E_REGEX");
    for (const auto source:{"begin IsMatch(1,'a'); end.","begin IsMatch('ab'); end.","begin MatchValue('ab','a',0); end.",
        "begin Writeln('ab'.IsMatch('a',0)); end.","begin Regex.IsMatch('ab','a',0); end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions options; options.allocation_limit=100;
    error([&]{(void)run("begin IsMatch('a','a'); end.","",options);},"E_LIMIT");
    options={}; options.instruction_limit=2000;
    error([&]{(void)run("begin IsMatch(StringOfChar('a',100)+'!','(a+)+$'); end.","",options);},"E_LIMIT");
    options={}; std::size_t polls=0; options.cancelled=[&]{return ++polls>12;};
    error([&]{(void)run("begin MatchValue(StringOfChar('a',100)+'!','(a+)+$'); end.","",options);},"E_CANCELLED");
    auto invalid=abc::compile("begin Writeln(IsMatch('ab','a')); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::call_builtin) instruction.type=abc::Type::string;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
}

void sequence_to_list_library() {
    result("begin var a:=Arr(1,2); var l:List<integer>:=ToList(a); l[0]:=9; l.Add(3); Writeln(a,' ',l,' ',l.ToArray()); var b:=l.ToList; l[1]:=8; Writeln(b,' ',l); Writeln(PABCSystem.ToList(new integer[0]).Count); end.","[1,2] [9,2,3] [9,2,3]\n[9,2,3] [9,8,3]\n0\n");
    result("begin var a:=Arr(2bi,1bi shl 80); var s:sequence of BigInteger:=a; var l:=s.ToList(); Writeln(l,' ',l.Contains(2bi)); l.Clear; Writeln(s.ToArray()); end.","[2,1208925819614629174706176] True\n[2,1208925819614629174706176]\n");
    result("type R=record n:integer; a:array of integer; end; begin var r:R; r.n:=1; r.a:=Arr(7); var a:=Arr(r); var l:=a.ToList(); l[0].n:=9; l[0].a[0]:=8; Writeln(a[0].n,' ',l[0].n,' ',a[0].a[0]); end.","1 9 8\n");
    result("begin var a:=new List<integer>; a.Add(1); foreach var x in a do begin var b:=a.ToList(); b[0]:=8; b.Add(9); Writeln(b); end; Writeln(a); end.","[8,9]\n[1]\n");
    result("begin var a:=Arr(1,2); var s:sequence of integer:=a; a[1]:=7; Writeln(s.ToList); var l:=Arr('ab','cd').ToList; Writeln(l); end.","[1,7]\n[ab,cd]\n");
    result("uses School; begin var ip:=new CalcIP('10.0.0.1',30); var s:=ip.GenAddr; var a:=s.ToList; Writeln(a[0].Value,' ',a[1].Value); a[0].Value:='1.2.3.4'; Writeln(s.ToList()[0].Value); end.","10.0.0.1 10.0.0.2\n10.0.0.1\n");
    result("function ToList(a:array of integer):integer; begin Result:=7; end; begin var a:=Arr(1,2); Writeln(ToList(a),' ',PABCSystem.ToList(a)); end.","7 [1,2]\n");
    for (const auto source:{"begin var a:array of integer; ToList(a); end.","begin var a:List<integer>:=nil; a.ToList(); end.",
        "begin var a:sequence of integer:=nil; a.ToList(); end."}) runtime_error(source,"E_NIL");
    runtime_error("begin var a:=Arr(1,2).ToList(); foreach var x in a do a[0]:=9; end.","E_MODIFIED");
    runtime_error("type R=record n:integer; end; begin var r:R; var a:=Arr(r).ToList(); foreach var x in a do a[0].n:=9; end.","E_MODIFIED");
    for (const auto source:{"begin ToList(nil); end.","begin ToList(1); end.","begin ToList(Arr(1),2); end.",
        "begin var a:List<real>:=Arr(1).ToList(); end.","begin var a:=new integer[1,2]; a.ToList(); end.",
        "begin var a:=Arr(1); a.ToList(1); end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions options; options.allocation_limit=8;
    error([&]{(void)run("begin var a:=Arr(1,2,3,4); Writeln(a.ToList()); end.","",options);},"E_LIMIT");
    options={}; options.instruction_limit=40;
    error([&]{(void)run("uses School; begin var ip:=new CalcIP('10.0.0.1',16); ip.GenAddr.ToList(); end.","",options);},"E_LIMIT");
    options={}; std::size_t polls=0; options.cancelled=[&]{return ++polls>4;};
    error([&]{(void)run("uses School; begin var ip:=new CalcIP('10.0.0.1',16); ip.GenAddr.ToList(); end.","",options);},"E_CANCELLED");
    auto invalid=abc::compile("begin var a:=Arr(1).ToList; Writeln(a.ToArray()); end.");
    std::size_t array=0;
    for (const auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_array) array=instruction.operand;
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_list) instruction.operand=array;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("begin Writeln(Arr(1).ToList()); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_list) instruction.operand=0;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    const auto types=abc::compile("begin var a:=new integer[0]; var s:sequence of integer:=a; var l:=s.ToList(); end.");
    const auto find=[&](abc::CompoundKind kind) {
        for (std::size_t i=0;i<types.types.size();++i) if (types.types[i].kind==kind) return static_cast<abc::Type>(64+i);
        throw std::runtime_error("Missing materialization test type");
    };
    abc::Values values{types,1'048'576};
    const auto source_array=values.array(find(abc::CompoundKind::array),1024);
    const auto view=abc::sequence_create(values,find(abc::CompoundKind::sequence),source_array,abc::SequenceProvider::array);
    options={}; options.instruction_limit=20;
    error([&]{(void)abc::sequence_collect(values,view,find(abc::CompoundKind::list),options);},"E_LIMIT");
    options={}; options.cancelled=[]{return true;};
    error([&]{(void)abc::sequence_collect(values,view,find(abc::CompoundKind::list),options);},"E_CANCELLED");
}

void sequence_queries_library() {
    result("begin var a:=Arr(4,7,9); var s:sequence of integer:=a; Writeln(a.Any,' ',Any(s),' ',Any(new integer[0])); Writeln(s.First(),' ',s.Last,' ',s.ElementAt(1)); Writeln(First(a),' ',PABCSystem.Last(a),' ',ElementAt(a,2)); Writeln(s.Contains(7),' ',Contains(a,8),' ',a.Contains(9)); end.","True True False\n4 9 7\n4 9 9\nTrue False True\n");
    result("begin var a:=Arr(1,2).ToList(); Writeln(a.First,' ',a.LastOrDefault(),' ',a.ElementAtOrDefault(2)); Writeln(a.Contains(2),' ',Contains(a,1)); a.Clear(); Writeln(a.Any(),' ',a.FirstOrDefault,' ',a.LastOrDefault); end.","1 2 0\nTrue True\nFalse 0 0\n");
    result("begin var a:=new string[0]; Writeln(a.FirstOrDefault=nil,' ',a.LastOrDefault=nil,' ',a.ElementAtOrDefault(-1)=nil); var b:=new string[1]; Writeln(b.First=nil,' ',b.Contains(nil)); b[0]:=nil; Writeln(b.First=nil,' ',b.Contains(nil)); Writeln((new char[0]).FirstOrDefault= #0,' ',(new boolean[0]).LastOrDefault); Writeln((new BigInteger[0]).FirstOrDefault,' ',(new uint64[0]).LastOrDefault); end.","True True True\nFalse False\nTrue True\nTrue False\n0 0\n");
    result("type R=record x:integer; s:string; end; begin var r:R; r.x:=7; var a:=Arr(r); var copy:=a.First; copy.x:=8; Writeln(a.First.x,' ',a.Contains(r),' ',Contains(a,copy)); var d: R:=(new R[0]).FirstOrDefault; Writeln(d.x,' ',d.s=nil); end.","7 True False\n0 True\n");
    result("begin var a:=Arr(1bi,1bi shl 80); var s:sequence of BigInteger:=a; Writeln(s.First,' ',s.Last); Writeln(s.Contains(1),' ',s.Contains(1bi shl 80),' ',s.Contains(2)); var t:=Arr((1,'ab'),(2,'cd')); Writeln(t.First.Item1,' ',t.Contains((2,'cd'))); end.","1 1208925819614629174706176\nTrue True False\n1 True\n");
    result("uses School; begin var ip:=new CalcIP('10.0.0.1',30); var s:=ip.GenAddr; Writeln(s.Any,' ',s.First.Value,' ',s.Last.Value,' ',s.ElementAt(1).Value); Writeln(s.ElementAtOrDefault(2)=nil,' ',s.Contains(nil)); var z:=new CalcIP('10.0.0.1',31); Writeln(z.GenAddr.Any,' ',z.GenAddr.FirstOrDefault=nil); end.","True 10.0.0.1 10.0.0.2 10.0.0.2\nTrue False\nFalse True\n");
    result("var a:array of integer; function Source:sequence of integer; begin Write('S'); Result:=a; end; function Index:integer; begin Write('I'); a[1]:=7; a:=Arr(9); Result:=1; end; begin a:=Arr(1,2); Writeln(ElementAt(Source,Index),' ',a); end.","SI7 [9]\n");
    result("var a:List<integer>; function Target:integer; begin Write('T'); a.Add(2); Result:=2; end; begin a:=new List<integer>; a.Add(1); Writeln(Contains(a,Target),' ',a.Count); end.","TTrue 2\n");
    result("function First(a:array of integer):integer; begin Result:=99; end; begin var a:=Arr(7,9); Writeln(First(a),' ',PABCSystem.First(a),' ',a.First); end.","99 7 7\n");
    result("begin var a:=Arr&<array of integer>(Arr(1)); var first:=a.First; first[0]:=7; Writeln(a[0][0]); end.","7\n");
    for (const auto source:{"begin First(new integer[0]); end.","begin Last(new integer[0]); end.",
        "begin var a:sequence of integer:=new integer[0]; a.First(); end."}) runtime_error(source,"E_EMPTY");
    for (const auto source:{"begin ElementAt(Arr(1),-1); end.","begin ElementAt(Arr(1),1); end.",
        "uses School; begin var ip:=new CalcIP('10.0.0.1',30); ip.GenAddr.ElementAt(2); end."}) runtime_error(source,"E_BOUNDS");
    for (const auto method:{"Any()","First()","Last()","FirstOrDefault()","LastOrDefault()","ElementAt(-1)","ElementAtOrDefault(-1)","Contains(1)"})
        runtime_error(std::string("begin var a:sequence of integer:=nil; a.")+method+"; end.","E_NIL");
    for (const auto source:{"begin Any(nil); end.","begin Any(Arr(1),True); end.","begin First(1); end.",
        "begin var a:=new integer[1,2]; First(a); end.","begin ElementAt(Arr(1),1.5); end.",
        "begin Contains(Arr(1),'ab'); end.","begin FirstOrDefault(Arr(1),7); end.",
        "begin var a:array of real; var x:integer:=a.First; end.","begin Writeln(Arr(1).Any(2)); end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions options; options.instruction_limit=1000; options.allocation_limit=300;
    require(run("uses School; begin var ip:=new CalcIP('128.0.0.1',2); Writeln(ip.GenAddr.Any,' ',ip.GenAddr.First.Value,' ',ip.GenAddr.ElementAt(2).Value); end.","",options)=="True 128.0.0.1 128.0.0.3\n","Any/First/ElementAt stop within a huge generator without materializing it");
    error([&]{(void)run("uses School; begin var ip:=new CalcIP('128.0.0.1',2); ip.GenAddr.Last; end.","",options);},"E_LIMIT");
    auto invalid=abc::compile("begin Writeln(Arr(1).First); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_query) instruction.operand=255;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("begin Writeln(Arr(1).First); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_query) instruction.type=abc::Type::integer;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("begin Writeln(Arr(1).First); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_query) instruction.operand=static_cast<std::size_t>(abc::SequenceQuery::contains);
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    const auto program=abc::compile("begin var a:=Arr(1,2); var s:sequence of integer:=a; var l:=a.ToList(); Writeln(s.First); end.");
    const auto find=[&](abc::CompoundKind kind) {
        for (std::size_t i=0;i<program.types.size();++i) if (program.types[i].kind==kind) return static_cast<abc::Type>(64+i);
        throw std::runtime_error("Missing query test type");
    };
    abc::Values values{program,1'048'576};
    const auto array=values.array(find(abc::CompoundKind::array),1024);
    const auto view=abc::sequence_create(values,find(abc::CompoundKind::sequence),array,abc::SequenceProvider::array);
    options={}; options.instruction_limit=1;
    require(std::get<bool>(abc::sequence_query(values,view,abc::SequenceQuery::contains,std::int32_t{0},options)),"Contains returns immediately on the first match");
    require(std::get<std::int32_t>(abc::sequence_query(values,view,abc::SequenceQuery::last,{},options))==0,"Last uses direct access for array views");
    error([&]{(void)abc::sequence_query(values,view,abc::SequenceQuery::contains,std::int32_t{1},options);},"E_LIMIT");
    options={}; options.cancelled=[]{return true;};
    error([&]{(void)abc::sequence_query(values,view,abc::SequenceQuery::contains,std::int32_t{1},options);},"E_CANCELLED");
    const auto list=values.array(find(abc::CompoundKind::list),1);
    values.own_list_cell(list->items[0],list);
    const auto list_view=abc::sequence_create(values,find(abc::CompoundKind::sequence),list,abc::SequenceProvider::list);
    options.cancelled=[&]{values.write(list->items[0],std::int32_t{7}); return false;};
    error([&]{(void)abc::sequence_query(values,list_view,abc::SequenceQuery::first,{},options);},"E_MODIFIED");
    try { (void)run("begin\nvar a:=new integer[0];\nFirst(a); end."); require(false,"Expected empty sequence diagnostic"); }
    catch (const abc::Error& caught) { require(caught.code=="E_EMPTY" && caught.location.line==3 && std::string_view(caught.what())=="Sequence contains no elements" && caught.russian=="Последовательность не содержит элементов","Empty sequence diagnostic carries location and both languages"); }
}

void sequence_single_library() {
    result("begin var a:=Arr(7); var s:sequence of integer:=a; Writeln(a.Single,' ',Single(s),' ',PABCSystem.SingleOrDefault(a)); var l:=a.ToList(); Writeln(l.SingleOrDefault()); l.Clear(); Writeln(l.SingleOrDefault,' ',(new string[0]).SingleOrDefault=nil); end.","7 7 7\n7\n0 True\n");
    result("type R=record x:integer; s:string; end; begin var r:R; r.x:=7; var a:=Arr(r); var b:=a.Single; b.x:=9; Writeln(a[0].x,' ',b.x); var d: R:=(new R[0]).SingleOrDefault; Writeln(d.x,' ',d.s=nil); var n:=new string[1]; n[0]:=nil; Writeln(n.Single=nil); end.","7 9\n0 True\nTrue\n");
    result("begin Writeln(Arr(1bi shl 80).Single,' ',(new BigInteger[0]).SingleOrDefault); Writeln(Arr((7,'ab')).Single.Item2); end.","1208925819614629174706176 0\nab\n");
    result("uses School; begin var ip:=new CalcIP('10.0.0.1',30); ip.Broadcast.Value:=ip.Network.Value; Writeln(ip.GenAddrBin.Single.Length,' ',SingleOrDefault(ip.GenAddrBin)=BinFormat(int64(ip.Network.Value10),4,'')); var z:=new CalcIP('10.0.0.1',31); Writeln(z.GenAddr.SingleOrDefault=nil); end.","32 True\nTrue\n");
    runtime_error("begin Single(new integer[0]); end.","E_EMPTY");
    for (const auto source:{"begin Single(Arr(1,2)); end.","begin SingleOrDefault(Arr(1,2)); end.",
        "begin var a:=Arr(1,2).ToList(); a.Single; end.",
        "uses School; begin var ip:=new CalcIP('10.0.0.1',30); ip.GenAddr.SingleOrDefault; end."}) runtime_error(source,"E_MANY");
    for (const auto source:{"begin var a:sequence of integer:=nil; a.Single; end.","begin var a:array of integer; SingleOrDefault(a); end."}) runtime_error(source,"E_NIL");
    for (const auto source:{"begin Single(nil); end.","begin SingleOrDefault(Arr(1),99); end.",
        "begin Writeln(Arr(1).Single(1)); end.","begin Single(new integer[1,1]); end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions options; options.instruction_limit=1000; options.allocation_limit=300;
    error([&]{(void)run("uses School; begin var ip:=new CalcIP('128.0.0.1',2); ip.GenAddr.Single; end.","",options);},"E_MANY");
    try { (void)run("begin\nvar a:=Arr(1,2);\na.SingleOrDefault; end."); require(false,"Expected multiple sequence diagnostic"); }
    catch (const abc::Error& caught) { require(caught.code=="E_MANY" && caught.location.line==3 && std::string_view(caught.what())=="Sequence contains more than one element" && caught.russian=="Последовательность содержит более одного элемента","Single diagnostic retains location and both languages"); }
}

void sequence_factories_library() {
    result("begin var a:=Arr(1,2); var s:=Seq(a); var view:sequence of integer:=a; a[0]:=9; Writeln(s.ToArray,' ',view.ToArray); Writeln(PABCSystem.Seq(3,4,5).ToList); Writeln(Seq(new integer[0]).Any); end.","[1,2] [9,2]\n[3,4,5]\nFalse\n");
    result("begin Writeln(Seq(byte(1),integer(2),int64(3)).ToArray); var a:=Arr(1); var b:=Arr(2); var nested:=Seq(a,b); a[0]:=7; Writeln(nested.ToArray); Writeln(Seq((1,'ab'),(2,'cd')).First.Item2); var s:string:=nil; Writeln(Seq(s,'ab').First=nil); end.","[1,2,3]\n[[7],[2]]\nab\nTrue\n");
    result("type R=record x:integer; a:array of integer; end; begin var r:R; r.x:=1; r.a:=Arr(7); var a:=Arr(r); var s:=Seq(a); a[0].x:=9; var copy:=s.First; copy.x:=4; copy.a[0]:=8; Writeln(s.First.x,' ',a[0].x,' ',s.First.a[0]); end.","1 9 8\n");
    result("begin Writeln(SeqFill(3,7).ToArray,' ',PABCSystem.SeqFill(0,7).Any); var s:=SeqFill(2,'ab'); foreach var x in s do Write(x); Writeln; foreach var x in s do Write(x); Writeln; end.","[7,7,7] False\nabab\nabab\n");
    result("type R=record x:integer; a:array of integer; end; begin var r:R; r.x:=1; r.a:=Arr(7); var s:=SeqFill(2,r); r.x:=9; var copy:=s.First; copy.x:=8; copy.a[0]:=4; Writeln(s.First.x,' ',s.Last.x,' ',s.Last.a[0]); var a:=s.ToArray; a[0].x:=5; Writeln(a[1].x,' ',s.First.x); end.","1 1 4\n1 1\n");
    result("begin var a:=Arr(1); var s:=SeqFill(2,a); a[0]:=7; Writeln(s.First=s.Last,' ',s.ToArray); var text:string:=nil; Writeln(SeqFill(1,text).Single=nil,' ',SeqFill(0,'ab').FirstOrDefault=nil); Writeln(SeqFill(2,1bi shl 80).ToArray); end.","True [[7],[7]]\nTrue True\n[1208925819614629174706176,1208925819614629174706176]\n");
    result("uses School; begin var a:=new Addr32('10.0.0.1'); var s:=SeqFill(2,a); a.Value:='10.0.0.7'; Writeln(s.First=s.Last,' ',s.First.Value); end.","True 10.0.0.7\n");
    result("begin var matrix:=new integer[1,1]; var s:=Seq(matrix); matrix[0,0]:=7; Writeln(s.First[0,0]); var l:=new List<integer>; l.Add(1); Writeln(Seq(l).First=l); end.","7\nTrue\n");
    result("function CountValue:integer; begin Write('N'); Result:=2; end; function ElementValue:integer; begin Write('V'); Result:=7; end; begin Writeln(SeqFill(CountValue,ElementValue).ToArray); end.","NV[7,7]\n");
    result("function Seq(n:integer):integer; begin Result:=99; end; begin Writeln(Seq(1),' ',PABCSystem.Seq(1).First); end.","99 1\n");
    for (const auto source:{"begin Seq(); end.","begin Seq(nil); end.","begin SeqFill(1,nil); end.",
        "begin SeqFill(1.5,7); end.","begin SeqFill(1); end.","begin Seq(1,True); end.",
        "begin var a:sequence of real:=Seq(1,2); end."}) compile_error(source,"E_TYPE");
    runtime_error("begin var a:array of integer; Seq(a); end.","E_NIL");
    runtime_error("begin SeqFill(-1,7); end.","E_RANGE");
    const auto negative=abc::compile("function ElementValue:integer; begin Write('V'); Result:=7; end; begin SeqFill(-1,ElementValue); end.");
    std::istringstream input; std::ostringstream output;
    error([&]{abc::execute(negative,input,output);},"E_RANGE");
    require(output.str()=="V","SeqFill evaluates its element argument before validating a negative count");
    abc::ExecutionOptions options; options.allocation_limit=20; options.instruction_limit=200;
    require(run("begin var s:=SeqFill(MaxInt,7); Writeln(s.First,' ',s.Any); foreach var x in s do begin Writeln(x); break; end; end.","",options)=="7 True\n7\n","SeqFill retains a single value for a huge lazy sequence");
    error([&]{(void)run("begin SeqFill(MaxInt,7).ToArray; end.","",options);},"E_LIMIT");
    options={}; options.instruction_limit=100;
    error([&]{(void)run("begin Count(SeqFill(1000,7)); end.","",options);},"E_LIMIT");
    std::string large="begin var s:=PABCSystem.Seq(";
    for (unsigned i=0;i<256;++i) { if (i) large+=","; large+=std::to_string(i); }
    large+="); Writeln(s.Count,' ',s.Last); end."; result(large,"256 255\n");
    auto invalid=abc::compile("begin var s:=Seq(1,2); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_snapshot) instruction.operand=0;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("begin var l:=new List<integer>; var s:sequence of integer:=l; end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_wrap) instruction.op=abc::Op::sequence_snapshot;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("begin var s:=SeqFill(2,7); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_repeat) instruction.operand=1;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("begin var s:=SeqFill(2,7); end.");
    invalid.constants[0]=std::int64_t{2}; invalid.code[0].type=abc::Type::int64;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    const auto program=abc::compile("begin var a:=new integer[0]; var s:=Seq(a); end.");
    const auto find=[&](abc::CompoundKind kind) {
        for (std::size_t i=0;i<program.types.size();++i) if (program.types[i].kind==kind) return static_cast<abc::Type>(64+i);
        throw std::runtime_error("Missing factory test type");
    };
    abc::Values values{program,1'048'576}; const auto array=values.array(find(abc::CompoundKind::array),1024);
    options={}; options.instruction_limit=10;
    error([&]{(void)abc::sequence_snapshot(values,find(abc::CompoundKind::sequence),array,options);},"E_LIMIT");
    options={}; options.cancelled=[]{return true;};
    error([&]{(void)abc::sequence_snapshot(values,find(abc::CompoundKind::sequence),array,options);},"E_CANCELLED");
    values.remaining=2;
    error([&]{(void)abc::sequence_snapshot(values,find(abc::CompoundKind::sequence),array,{});},"E_LIMIT");
    try { (void)run("begin\nSeqFill(-1,7);\nend."); require(false,"Expected sequence count diagnostic"); }
    catch (const abc::Error& caught) { require(caught.code=="E_RANGE" && caught.location.line==2 && std::string_view(caught.what())=="Sequence count cannot be negative" && caught.russian=="Число элементов последовательности не может быть отрицательным","SeqFill count error retains source position and both languages"); }
}

void sequence_ranges_library() {
    result("begin Writeln(Range(1,4).ToArray,' ',PABCSystem.Range(byte(2),word(3)).ToList); Writeln(Range(3,1).Any,' ',Range(2,2).Single); foreach var c in Range('а','в') do Write(c); Writeln; Writeln(Range('a','c').Contains('b')); end.","[1,2,3,4] [2,3]\nFalse 2\nабв\nTrue\n");
    result("begin Writeln(Range(not(MaxInt),not(MaxInt)+1).ToArray,' ',Range(MaxInt,MaxInt).Single); Writeln(Ord(Range(#65534,#65535).Last),' ',Range('z','a').Count); Writeln(Range(3,1)=Range(9,2),' ',Range(1,2)=Range(1,2)); end.","[-2147483648,-2147483647] 2147483647\n65535 0\nTrue False\n");
    result("function FirstBound:integer; begin Write('A'); Result:=3; end; function LastBound:integer; begin Write('B'); Result:=5; end; begin Writeln(Range(FirstBound,LastBound).ToArray); end.","AB[3,4,5]\n");
    result("begin var s:=Range(1,2); foreach var x in s do foreach var y in s do Write(x,y,';'); Writeln; var a:=s.ToArray; a[0]:=9; Writeln(s.First,' ',s.Last); end.","11;12;21;22;\n1 2\n");
    result("uses School; begin Writeln(Range(-3,4).MinMax); end.","(-3,4)\n");
    result("function Range(a,b:integer):integer; begin Result:=99; end; begin Writeln(Range(1,2),' ',PABCSystem.Range(1,2).ToArray); end.","99 [1,2]\n");
    for (const auto source:{"begin Range(0,MaxInt); end.","begin Range(not(MaxInt),0); end.","begin Range(not(MaxInt),MaxInt); end."}) runtime_error(source,"E_OVERFLOW");
    runtime_error("begin Range(1,2).ElementAt(2); end.","E_BOUNDS");
    for (const auto source:{"begin Range(1,3,'x'); end.","begin Range(1bi,2.5); end.","begin Range(1.0,2.0); end.",
        "begin Range('ab','cd'); end.","begin Range(1); end.","begin Range(nil,nil); end.",
        "begin var s:sequence of real:=Range(1,2); end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions options; options.allocation_limit=20; options.instruction_limit=200;
    require(run("begin var s:=Range(1,MaxInt); Writeln(s.First,' ',s.Any); foreach var x in s do begin Writeln(x); break; end; end.","",options)=="1 True\n1\n","Large Range is lazy and supports early termination with a constant allocation budget");
    error([&]{(void)run("begin Range(1,MaxInt).ToArray; end.","",options);},"E_LIMIT");
    options={}; options.instruction_limit=100;
    error([&]{(void)run("begin Count(Range(1,1000)); end.","",options);},"E_LIMIT");
    auto invalid=abc::compile("begin var s:=Range(1,2); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_range) instruction.operand=2;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("begin var s:=Range(1,2); var r:=SeqFill(2,1.5); end.");
    abc::Type reals=abc::Type::invalid;
    for (std::size_t i=0;i<invalid.types.size();++i) if (invalid.types[i].kind==abc::CompoundKind::sequence && invalid.types[i].element==abc::Type::real) reals=static_cast<abc::Type>(64+i);
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_range) instruction.type=reals;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
}

void stepped_ranges_library() {
    result("begin Writeln(Range(1,8,3).ToArray,' ',Range(8,1,-3).ToList); Writeln(PABCSystem.Range(byte(1),word(5),smallint(2)).ToArray); Writeln(Range(1,5,-1).Any,' ',Range(5,1,1).Count); end.","[1,4,7] [8,5,2]\n[1,3,5]\nFalse 0\n");
    result("begin Writeln(Range('а','ж',2).ToArray,' ',Range('z','t',-2).ToList); Writeln(Ord(Range(#65535,#0,-65535).Last),' ',Range('a','z',MaxInt).First); end.","[а,в,д,ж] [z,x,v,t]\n0 a\n");
    result("begin Writeln(Range(not(MaxInt),0,MaxInt).ToArray); Writeln(Range(MaxInt,0,not(MaxInt)).ToArray); Writeln(Range(7,7,1).Single,' ',Range(7,7,-1).Single); end.","[-2147483648,-1]\n[2147483647]\n7 7\n");
    result("function A:integer; begin Write('A'); Result:=1; end; function B:integer; begin Write('B'); Result:=6; end; function S:integer; begin Write('S'); Result:=2; end; begin Writeln(Range(A,B,S).ToArray); end.","ABS[1,3,5]\n");
    result("begin var s:=Range(1,3,2); foreach var x in s do foreach var y in s do Write(x,y,';'); Writeln; Writeln(s.ToArray,' ',s.ToArray); end.","11;13;31;33;\n[1,3] [1,3]\n");
    result("begin var s:=Range(1,2,0); Writeln('created'); Writeln(s.ElementAtOrDefault(-1)); end.","created\n0\n");
    result("begin var s:=Range(MaxInt,MaxInt,1); Writeln(s.First,' ',s.Any,' ',s.Contains(MaxInt),' ',s.ElementAt(0)); foreach var x in s do begin Writeln(x); break; end; end.","2147483647 True True 2147483647\n2147483647\n");
    result("begin foreach var x in Range(not(MaxInt),not(MaxInt),-1) do begin Writeln(x); break; end; foreach var x in Range('a','a',MaxInt) do begin Writeln(x); break; end; end.","-2147483648\na\n");
    result("begin var n:=0; foreach var x in Range(5,0,-2) do begin if x=3 then continue; n:=n+x; end; Writeln(n); end.","6\n");
    result("uses School; begin Writeln(Range(-5,5,3).MinMax); end.","(-5,4)\n");
    for (const auto suffix:{"Any","First","FirstOrDefault","Last","Single","SingleOrDefault","Count","ToArray","ToList","Contains(1)","ElementAt(0)"})
        runtime_error("begin Range(1,2,0)."+std::string(suffix)+"; end.","E_RANGE");
    runtime_error("begin foreach var x in Range(2,1,0) do Writeln(x); end.","E_RANGE");
    runtime_error("uses School; begin Range(1,2,0).MinMax; end.","E_RANGE");
    for (const auto suffix:{"Last","LastOrDefault","Single","SingleOrDefault","Count","ToArray","ToList","Contains(0)","ElementAt(1)","ElementAtOrDefault(1)"})
        runtime_error("begin Range(MaxInt,MaxInt,1)."+std::string(suffix)+"; end.","E_OVERFLOW");
    runtime_error("uses School; begin Range(MaxInt,MaxInt,1).MinMax; end.","E_OVERFLOW");
    runtime_error("begin Range('a','a',MaxInt).Last; end.","E_OVERFLOW");
    runtime_error("begin Range(not(MaxInt),not(MaxInt),-1).Count; end.","E_OVERFLOW");
    runtime_error("begin Range(MaxInt,not(MaxInt),not(MaxInt)).ToArray; end.","E_OVERFLOW");
    runtime_error("begin Range(MaxInt-1,MaxInt,1).Single; end.","E_MANY");
    for (const auto source:{"begin Range(1,3,True); end.","begin Range(1,3,nil); end.","begin Range(1,3,1,1); end.","begin Range('ab','cd',1); end.","begin Range(1bi,3bi,1.5); end."}) compile_error(source,"E_TYPE");
    for (const auto source:{"begin foreach var x in Range(MaxInt,MaxInt,1) do Write(x); end.","begin foreach var x in Range(MaxInt,MaxInt,1) do begin Write(x); continue; end; end."}) {
        auto p=abc::compile(source); std::istringstream in; std::ostringstream out;
        error([&]{abc::execute(p,in,out);},"E_OVERFLOW");
        require(out.str()=="2147483647","Final Range value is observable before overflow on resume");
    }
    abc::ExecutionOptions options; options.allocation_limit=20; options.instruction_limit=200;
    require(run("begin var s:=Range(not(MaxInt),MaxInt,1); Writeln(s.First,' ',s.Any); foreach var x in s do begin Writeln(x); break; end; end.","",options)=="-2147483648 True\n-2147483648\n","Full-width stepped Range keeps a constant allocation budget and a 64-bit length");
    error([&]{(void)run("begin Range(not(MaxInt),MaxInt,1).ToArray; end.","",options);},"E_LIMIT");
    options={}; options.instruction_limit=100;
    error([&]{(void)run("begin Range(1,1000,1).Last; end.","",options);},"E_LIMIT");
    try { (void)run("begin\nvar s:=Range(1,2,0);\ns.Any;\nend."); require(false,"Expected zero-step diagnostic"); }
    catch (const abc::Error& caught) { require(caught.code=="E_RANGE" && caught.location.line==3 && std::string_view(caught.what())=="Sequence step cannot be zero" && caught.russian=="Шаг последовательности не может быть равен нулю","Range zero-step error is deferred to enumeration with both languages"); }
    auto invalid=abc::compile("begin foreach var x in Range(1,2,1) do Writeln(x); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_resume) instruction.operand=1;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("begin var s:=Range(1,2,1); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_range) instruction.operand=0;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    // Independent small-domain corpus: integer arithmetic gives exact expected values.
    for (int a=-3;a<=3;++a) for (int b=-3;b<=3;++b) for (int step:{-3,-1,1,3}) {
        std::string expected="["; bool comma=false;
        for (int x=a;step>0 ? x<=b : x>=b;x+=step) { if (comma) expected+=","; comma=true; expected+=std::to_string(x); }
        expected+="]\n";
        result("begin Writeln(Range("+std::to_string(a)+","+std::to_string(b)+","+std::to_string(step)+").ToArray); end.",expected);
    }
}

void big_ranges_library() {
    result("begin var s:sequence of BigInteger:=Range(2bi,5bi); Writeln(s.ToArray,' ',PABCSystem.Range(8bi,2bi,-3bi).ToList); Writeln(Range(3bi,1bi).Any,' ',Range(1bi,3bi,-1bi).Count,' ',Range(7bi,7bi).Single); end.","[2,3,4,5] [8,5,2]\nFalse 0 7\n");
    result("begin Writeln(Range(1,5bi,word(2)).ToArray,' ',Range(byte(5),1,-2bi).ToArray); Writeln(Range(int64(9223372036854775806),MaxInt64,1bi).ToArray); Writeln(Range(MaxUInt64,18446744073709551617bi).ToArray); end.","[1,3,5] [5,3,1]\n[9223372036854775806,9223372036854775807]\n[18446744073709551615,18446744073709551616,18446744073709551617]\n");
    result("begin var start:=1000000000000000000000000000000bi; var s:=Range(start,start+6,2); Writeln(s.ToArray); Writeln(s.First=start,' ',s.Last=start+6,' ',s.ElementAt(2)=start+4,' ',s.Contains(start+2)); Writeln(s.Count,' ',s.ElementAtOrDefault(9),' ',Range(1bi,0bi).FirstOrDefault); end.","[1000000000000000000000000000000,1000000000000000000000000000002,1000000000000000000000000000004,1000000000000000000000000000006]\nTrue True True True\n4 0 0\n");
    result("function A:BigInteger; begin Write('A'); Result:=1; end; function B:BigInteger; begin Write('B'); Result:=6; end; function S:BigInteger; begin Write('S'); Result:=2; end; begin Writeln(Range(A,B,S).ToArray); end.","ABS[1,3,5]\n");
    result("begin var s:=Range(1bi,3bi); foreach var x in s do foreach var y in s do Write(x,y,';'); Writeln; Writeln(s.ToArray,' ',s.ToArray); var a:=s.ToArray; a[0]:=9; Writeln(s.First); end.","11;12;13;21;22;23;31;32;33;\n[1,2,3] [1,2,3]\n1\n");
    result("begin var a:=1bi; var b:=5bi; var step:=2bi; var s:=Range(a,b,step); a:=9; b:=0; step:=0; Writeln(s.ToArray); var r:=Range(1bi,2bi,0bi); Writeln('created ',r.ElementAtOrDefault(-1)); end.","[1,3,5]\ncreated 0\n");
    result("uses School; begin Writeln(Range(-10bi,10bi,3bi).MinMax,' ',Range(1bi,0bi).MinMax); end.","(-10,8) (0,0)\n");
    result("begin var n:=0bi; foreach var x in Range(5bi,0bi,-2bi) do begin if x=3bi then continue; n:=n+x; end; Writeln(n); end.","6\n");
    result("begin var p:=1bi shl 65535; var s:=Range(-p,p,1bi); Writeln(s.First= -p,' ',s.Any,' ',s.ElementAt(1)= -p+1); foreach var x in s do begin Writeln(x= -p); break; end; end.","True True True\nTrue\n");
    result("begin var p:=1bi shl 65535; var s:=Range(p,p,p); Writeln(s.First=p,' ',s.Contains(p)); foreach var x in s do begin Writeln(x=p); break; end; end.","True True\nTrue\n");
    for (const auto suffix:{"Any","First","Last","Single","Count","ToArray","ToList","Contains(1bi)","ElementAt(0)"})
        runtime_error("begin Range(1bi,2bi,0bi)."+std::string(suffix)+"; end.","E_RANGE");
    runtime_error("begin foreach var x in Range(2bi,1bi,0bi) do Writeln(x); end.","E_RANGE");
    runtime_error("uses School; begin Range(1bi,2bi,0bi).MinMax; end.","E_RANGE");
    runtime_error("begin Range(1bi,3bi).Single; end.","E_MANY");
    runtime_error("begin Range(3bi,1bi).First; end.","E_EMPTY");
    runtime_error("begin Range(1bi,3bi).ElementAt(3); end.","E_BOUNDS");
    runtime_error("begin Range(1bi,3bi).ElementAt(-1); end.","E_BOUNDS");
    for (const auto suffix:{"Last","Single","Count","ToArray","ToList","Contains(0bi)","ElementAt(1)"})
        runtime_error("begin var p:=1bi shl 65535; Range(p,p,p)."+std::string(suffix)+"; end.","E_LIMIT");
    for (const auto source:{"begin Range(1bi,3bi,True); end.","begin Range(1bi,3bi,1.5); end.","begin var s:sequence of integer:=Range(1bi,3bi); end.","begin var s:sequence of real:=Range(1bi,3bi); end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions options; options.allocation_limit=64; options.instruction_limit=500;
    require(run("begin var s:=Range(0bi,1bi shl 100); Writeln(s.First,' ',s.Any); foreach var x in s do begin Writeln(x); break; end; end.","",options)=="0 True\n0\n","BigInteger Range with more than uint64 elements starts with bounded memory");
    error([&]{(void)run("begin Range(0bi,1bi shl 100).Count; end.","",options);},"E_LIMIT");
    error([&]{(void)run("begin Range(0bi,1bi shl 100).ToList; end.","",options);},"E_LIMIT");
    const auto p=abc::compile("begin var s:=Range(1bi,3bi); end.");
    abc::Type type=abc::Type::invalid;
    for (std::size_t i=0;i<p.types.size();++i) if (p.types[i].kind==abc::CompoundKind::sequence) type=static_cast<abc::Type>(64+i);
    abc::Values values{p,1000}; const auto a=abc::BigInteger::from_signed(1),b=abc::BigInteger::from_signed(3);
    const auto s=abc::sequence_range_big(values,type,a,b,a),cursor=abc::sequence_begin(values,s);
    require(!abc::sequence_known_length(cursor,{}).has_value(),"BigInteger Range does not precompute or narrow its length");
    options={}; options.cancelled=[]{return true;};
    error([&]{(void)abc::sequence_resume(values,cursor,0,options);},"E_CANCELLED");
    options={};
    require(abc::sequence_resume(values,cursor,0,options) && abc::sequence_resume(values,cursor,0,options),"Cursor resume is idempotent at the same position");
    require(std::get<abc::BigInteger>(abc::sequence_at(values,cursor,0,options))==a,"Repeated resume does not advance BigInteger values");
    require(abc::sequence_resume(values,cursor,1,options) && std::get<abc::BigInteger>(abc::sequence_at(values,cursor,1,options))==abc::BigInteger::from_signed(2),"BigInteger cursor advances exactly once");
    error([&]{(void)abc::sequence_resume(values,cursor,3,options);},"E_BYTECODE");
    error([&]{(void)abc::sequence_resume(values,cursor,0,options);},"E_BYTECODE");
    auto invalid=abc::compile("begin var s:=Range(1bi,2bi,1bi); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_range) instruction.operand=0;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    // Exercise every direction against a fixed-integer independent corpus.
    for (int first=-3;first<=3;++first) for (int last=-3;last<=3;++last) for (int step:{-3,-1,1,3}) {
        std::string expected="["; bool comma=false;
        for (int x=first;step>0 ? x<=last : x>=last;x+=step) { if (comma) expected+=","; comma=true; expected+=std::to_string(x); }
        expected+="]\n";
        result("begin Writeln(Range("+std::to_string(first)+"bi,"+std::to_string(last)+"bi,"+std::to_string(step)+"bi).ToArray); end.",expected);
    }
}

void partition_points_library() {
    result("begin var s:sequence of real:=PartitionPoints(0,1,4); Writeln(s.ToArray,' ',s.Count); Writeln(Linspace(1,0,5).ToList); Writeln(PABCSystem.Linspace(2,2,3).ToArray,' ',PABCSystem.PartitionPoints(3,1,2).ToArray); end.","[0,0.25,0.5,0.75,1] 5\n[1,0.75,0.5,0.25,0]\n[2,2,2] [3,2,1]\n");
    result("begin var s:=Linspace(0,1,11); Writeln(s.Count,' ',s.Last<>1,' ',s.ElementAt(1)=0.1); var a:=1e16; var b:=a+4; var p:=PartitionPoints(a,b,4); Writeln(p.Count,' ',p.Last=a,' ',p.Last<>b); end.","11 True True\n5 True True\n");
    result("begin var s:=PartitionPoints(1,3,2); foreach var x in s do foreach var y in s do Write(x,':',y,';'); Writeln; Writeln(s.ToArray,' ',s.ToArray); var a:=s.ToArray; a[0]:=9; Writeln(s.First); end.","1:1;1:2;1:3;2:1;2:2;2:3;3:1;3:2;3:3;\n[1,2,3] [1,2,3]\n1\n");
    result("uses School; begin Writeln(PartitionPoints(-1,1,4).MinMax,' ',Linspace(1,1,2).Contains(1.0)); end.","(-1,1) True\n");
    result("function A:real; begin Write('A'); Result:=0; end; function B:real; begin Write('B'); Result:=1; end; function N:integer; begin Write('N'); Result:=2; end; begin Writeln(PartitionPoints(A,B,N).ToArray); Writeln(Linspace(A,B,N).ToArray); end.","ABN[0,0.5,1]\nABN[0,1]\n");
    result("begin var p:=PartitionPoints(0,1,0); var s:=Linspace(0,1,1); Writeln('created ',p.ElementAtOrDefault(-1),' ',s.ElementAtOrDefault(-1)); end.","created 0 0\n");
    result("begin var s:=PartitionPoints(0,1e308,1); Writeln(s.First,' ',s.Any,' ',s.Contains(1e308),' ',s.ElementAt(1)=1e308); foreach var x in s do begin Writeln(x); break; end; end.","0 True True True\n0\n");
    for (const auto suffix:{"Any","First","Last","Single","Count","ToArray","ToList","Contains(0.0)","ElementAt(0)"}) {
        runtime_error("begin PartitionPoints(0,1,0)."+std::string(suffix)+"; end.","E_RANGE");
        runtime_error("begin Linspace(0,1,1)."+std::string(suffix)+"; end.","E_RANGE");
    }
    runtime_error("begin PartitionPoints(0,1,-1).Any; end.","E_RANGE");
    runtime_error("begin Linspace(0,1,0).Any; end.","E_RANGE");
    runtime_error("begin Linspace(0,1,not(MaxInt)); end.","E_OVERFLOW");
    runtime_error("begin foreach var x in PartitionPoints(0,1,0) do Writeln(x); end.","E_RANGE");
    runtime_error("uses School; begin PartitionPoints(0,1,0).MinMax; end.","E_RANGE");
    for (const auto suffix:{"Last","Single","Count","ToArray","ToList","Contains(-1.0)","ElementAt(2)"})
        runtime_error("begin PartitionPoints(0,1e308,1)."+std::string(suffix)+"; end.",std::string_view(suffix)=="Single" ? "E_MANY" : "E_OVERFLOW");
    runtime_error("begin PartitionPoints(-1e308,1e308,1).First; end.","E_OVERFLOW");
    for (const auto source:{"begin PartitionPoints(0,1,2.0); end.","begin Linspace(0,1,2bi); end.","begin PartitionPoints(0bi,1,2); end.","begin Linspace(0,1); end.","begin var s:sequence of integer:=Linspace(0,1,2); end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions options; options.allocation_limit=64; options.instruction_limit=500;
    require(run("begin var s:=PartitionPoints(0,1,MaxInt); Writeln(s.First,' ',s.Any); foreach var x in s do begin Writeln(x); break; end; end.","",options)=="0 True\n0\n","PartitionPoints supports n+1 above int32 without materialization");
    error([&]{(void)run("begin PartitionPoints(0,1,MaxInt).ToArray; end.","",options);},"E_LIMIT");
    error([&]{(void)run("begin Linspace(0,1,1000).Last; end.","",options);},"E_LIMIT");
    auto p=abc::compile("begin var s:=PartitionPoints(0,1,2); end.");
    for (auto& instruction:p.code) if (instruction.op==abc::Op::sequence_partition) instruction.operand=2;
    error([&]{abc::verify(p);},"E_BYTECODE");
    p=abc::compile("begin var s:=Linspace(0,1,2); var a:=Range(1,2); end.");
    abc::Type integer_sequence=abc::Type::invalid;
    for (std::size_t i=0;i<p.types.size();++i) if (p.types[i].kind==abc::CompoundKind::sequence && p.types[i].element==abc::Type::integer) integer_sequence=static_cast<abc::Type>(64+i);
    for (auto& instruction:p.code) if (instruction.op==abc::Op::sequence_partition) instruction.type=integer_sequence;
    error([&]{abc::verify(p);},"E_BYTECODE");
    try { (void)run("begin\nvar s:=PartitionPoints(0,1,0);\ns.Any;\nend."); require(false,"Expected partition count diagnostic"); }
    catch (const abc::Error& caught) { require(caught.code=="E_RANGE" && caught.location.line==3 && std::string_view(caught.what())=="Partition count must be positive" && caught.russian=="Число частей разбиения должно быть положительным","Partition count validation is deferred with both languages and the consumer position"); }
}

void real_ranges_library() {
    result("begin var s:sequence of real:=Range(0,1,0.25); Writeln(s.ToArray,' ',s.Count); Writeln(PABCSystem.Range(1.0,0,-0.25).ToList); Writeln(Range(int64(1),3,int64(1)).ToArray); end.","[0,0.25,0.5,0.75,1] 5\n[1,0.75,0.5,0.25,0]\n[1,2,3]\n");
    result("begin var s:=Range(0,1,0.1); Writeln(s.Count,' ',s.Last=1,' ',s.ToArray[10]=1,' ',s.Contains(1.0),' ',s.ElementAt(3)=3*0.1); Writeln(Range(1,0,-0.1).Last=0); Writeln(Range(0,1,0.3).Last=3*0.3); end.","11 True True True True\nTrue\nTrue\n");
    result("begin Writeln(Range(0,1,0.4).Count,' ',Range(0,1,0.4).Last=0.8); Writeln(Range(0,1,0.6).Count,' ',Range(0,1,0.6).Last=0.6); Writeln(Range(0,1,2.0).Single,' ',Range(0,1,3.0).Single); Writeln(Range(3,0,0.5).Any,' ',Range(0,3,-0.5).Count); end.","3 True\n2 True\n0 0\nFalse 0\n");
    result("begin Writeln(Range(0,1,0.500000000000005).Last=1,' ',Range(0,1,0.500000000000006).Count); Writeln(Range(0,1,0.499999999999995).Last=1,' ',Range(0,1,0.499999999999994).Last<>1); end.","True 2\nTrue True\n");
    result("begin var a:=1e14; var s:=Range(a,a+1,0.01); Writeln(s.Count,' ',s.ElementAt(5)=a+5*0.01,' ',s.Last=a+1); Writeln(Range(0,7.92281625142643e28,7.92281625142643e28).Count); end.","101 True True\n2\n");
    result("begin var s:=Range(0,1,0.5); foreach var x in s do foreach var y in s do Write(x,':',y,';'); Writeln; var a:=s.ToArray; a[0]:=9; Writeln(s.ToList,' ',s.ToArray); end.","0:0;0:0.5;0:1;0.5:0;0.5:0.5;0.5:1;1:0;1:0.5;1:1;\n[0,0.5,1] [0,0.5,1]\n");
    result("uses School; begin Writeln(Range(-1,1,0.5).MinMax); var s:=Range(1,2,0.0); Writeln('created ',s.ElementAtOrDefault(-1)); end.","(-1,1)\ncreated 0\n");
    result("function A:real; begin Write('A'); Result:=0; end; function B:real; begin Write('B'); Result:=1; end; function S:real; begin Write('S'); Result:=0.5; end; begin Writeln(Range(A,B,S).ToArray); end.","ABS[0,0.5,1]\n");
    result("begin Writeln(Range(1e40,1e40,1e40).Single=1e40,' ',Range(1e40,0,1e40).Any); end.","True False\n");
    for (const auto suffix:{"Any","First","Last","Count","ToArray","ToList","Contains(0.0)","ElementAt(0)","SingleOrDefault"}) runtime_error("begin Range(0,1,0.0)."+std::string(suffix)+"; end.","E_RANGE");
    runtime_error("begin foreach var x in Range(0,1,0.0) do Writeln(x); end.","E_RANGE");
    runtime_error("uses School; begin Range(0,1,0.0).MinMax; end.","E_RANGE");
    for (const auto source:{"begin Range(0,1,1e-29).Any; end.","begin Range(0.0,1e-29,1e-30).First; end.","begin Range(1e16,1e16+2,1.0).First; end.","begin Range(0.0,1e28,1e-28).First; end."}) runtime_error(source,"E_DIV_ZERO");
    for (const auto source:{"begin Range(0,1e29,1.0).First; end.","begin Range(-7e28,7e28,1e28).First; end.","begin Range(0,1,1e29).First; end.","begin Range(0,1e29,1e-99).First; end."}) runtime_error(source,"E_OVERFLOW");
    runtime_error("begin Range(0.0,2147483648,1).First; end.","E_OVERFLOW");
    runtime_error("begin Range(0,1,0.5).Single; end.","E_MANY");
    runtime_error("begin Range(1,0,0.5).First; end.","E_EMPTY");
    runtime_error("begin Range(0,1,0.5).ElementAt(3); end.","E_BOUNDS");
    for (const auto source:{"begin Range(0.0,1.0); end.","begin Range(0.0,1.0,True); end.","begin Range(0bi,1,0.5); end.","begin var s:sequence of integer:=Range(0,1,0.5); end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions options; options.allocation_limit=512; options.instruction_limit=10000;
    require(run("begin var s:=Range(0.0,MaxInt,1); Writeln(s.First,' ',s.Any); foreach var x in s do begin Writeln(x); break; end; end.","",options)=="0 True\n0\n","Real Range supports more than int32 elements with bounded planning and early exits");
    error([&]{(void)run("begin Range(0.0,MaxInt,1).ToArray; end.","",options);},"E_LIMIT");
    options.allocation_limit=64;
    error([&]{(void)run("begin Range(0,1,0.5).First; end.","",options);},"E_LIMIT");
    const auto p=abc::compile("begin end."); abc::Values values{p,300}; options={};
    const auto plan=abc::real_range_plan(values,0,1,0.4,options);
    require(plan.prefix==2 && plan.count==3 && !plan.snap,"Decimal reciprocal uses midpoint-to-even rounding");
    require(values.remaining==300,"Decimal planning releases its bounded scratch allocation");
    options.cancelled=[]{return true;};
    error([&]{(void)abc::real_range_plan(values,0,1,0.5,options);},"E_CANCELLED");
    require(values.remaining==300,"Decimal planning releases scratch after cancellation");
    options={}; options.instruction_limit=1;
    error([&]{(void)abc::real_range_plan(values,0,1,0.5,options);},"E_LIMIT");
    require(values.remaining==300,"Decimal planning releases scratch after a work limit");
    try { (void)run("begin\nvar s:=Range(0,1e29,1.0);\ns.Any;\nend."); require(false,"Expected Decimal overflow"); }
    catch (const abc::Error& caught) { require(caught.code=="E_OVERFLOW" && caught.location.line==3 && std::string_view(caught.what())=="Decimal overflow" && caught.russian=="Переполнение десятичного числа","Decimal overflow is deferred and bilingual at the consumer position"); }
    auto invalid=abc::compile("begin var s:=Range(0,1,0.5); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_range) instruction.operand=0;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    // Exact quarter-unit corpus, with independent fixed-integer expected values.
    const auto quarter=[](int n){
        const auto magnitude=n<0 ? -n : n; const std::array<std::string_view,4> suffix={"",".25",".5",".75"};
        return (n<0 ? std::string{"-"} : std::string{})+std::to_string(magnitude/4)+std::string(suffix[magnitude%4]);
    };
    for (int a=-4;a<=4;++a) for (int b=-4;b<=4;++b) for (int step:{-3,-1,1,3}) {
        std::string expected="["; bool comma=false;
        for (int x=a;step>0 ? x<=b : x>=b;x+=step) { if (comma) expected+=","; comma=true; expected+=quarter(x); }
        expected+="]\n";
        result("begin Writeln(Range("+quarter(a)+","+quarter(b)+","+quarter(step)+").ToArray); end.",expected);
    }
}

void numeric_aggregates_library() {
    result("begin var a:=Arr(1,2,3,4); var s:integer:=a.Sum; var p:int64:=a.Product; var m:real:=a.Average; Writeln(s,' ',p,' ',m); Writeln(Sum(a),' ',PABCSystem.Product(a),' ',Average(a)); Writeln(Range(1,4).Sum,' ',Range(1,4).Product,' ',Range(1,4).Average); end.","10 24 2.5\n10 24 2.5\n10 24 2.5\n");
    result("begin Writeln(Arr(MaxInt,MaxInt).Average,' ',Arr(MaxInt,MaxInt).Product); var a:=Arr(int64(1),int64(-2),int64(4)); Writeln(a.Sum,' ',a.Product,' ',a.Average); Writeln(Arr(not MaxInt64,int64(1)).Product); end.","2147483647 4611686014132420609\n3 -8 1\n-9223372036854775808\n");
    result("begin Writeln(Arr(0.25,0.5,0.75).Sum,' ',Arr(0.25,0.5,0.75).Average,' ',Arr(0.25,0.5,0.75).Product); Writeln(Arr(1e16,1.0,-1e16).Sum); Writeln(Arr(1bi,2bi).Sum,' ',Arr(1bi,2bi).Average,' ',Arr(-3bi,7bi).Product); Writeln(Arr(1bi shl 2000,-(1bi shl 2000)).Average); end.","1.5 0.5 0.09375\n0\n3 1.5 -21\n0\n");
    result("begin Writeln((new integer[0]).Sum,' ',(new integer[0]).Product,' ',(new int64[0]).Sum,' ',(new int64[0]).Product); Writeln((new real[0]).Sum,' ',(new real[0]).Product,' ',(new BigInteger[0]).Sum,' ',(new BigInteger[0]).Product,' ',(new BigInteger[0]).Average); var a:=new List<integer>; a.Add(2); a.Add(3); Writeln(a.Sum(),' ',a.Average(),' ',a.Product()); end.","0 1 0 1\n0 1 0 1 0\n5 2.5 6\n");
    result("function Sum(a:array of integer):integer; begin Result:=99; end; begin var a:=Arr(1,2,3); Writeln(Sum(a),' ',PABCSystem.Sum(a),' ',a.Sum); end.","99 6 6\n");
    result("function A:array of integer; begin Write('A'); Result:=Arr(1,2,3); end; begin Writeln(Sum(A)); end.","A6\n");
    for (const auto source:{"begin Arr(MaxInt,1,-1).Sum; end.","begin Arr(not(MaxInt),-1,1).Sum; end.","begin Arr(MaxInt64,int64(1)).Sum; end.","begin Arr(MaxInt64,MaxInt64).Average; end.","begin Arr(MaxInt,MaxInt,MaxInt).Product; end.","begin Arr(not MaxInt64,int64(-1)).Product; end."}) runtime_error(source,"E_OVERFLOW");
    runtime_error("begin Arr(1bi shl 2000,1bi shl 2000).Average; end.","E_OVERFLOW");
    runtime_error("begin var p:=1bi shl 65535; Arr(p,p).Sum; end.","E_LIMIT");
    runtime_error("begin var p:=1bi shl 65535; Arr(p,2bi).Product; end.","E_LIMIT");
    for (const auto method:{"Sum","Average","Product"}) {
        runtime_error("begin var s:sequence of integer; s."+std::string(method)+"; end.","E_NIL");
        runtime_error("begin Range(MaxInt,MaxInt,1)."+std::string(method)+"; end.","E_OVERFLOW");
        runtime_error("begin Range(0,1,0.0)."+std::string(method)+"; end.","E_RANGE");
    }
    runtime_error("begin Writeln((new integer[0]).Average); end.","E_EMPTY");
    runtime_error("begin Writeln((new int64[0]).Average); end.","E_EMPTY");
    runtime_error("begin Writeln((new real[0]).Average); end.","E_EMPTY");
    // Zero cannot hide later generator failures or skip the rest of the input.
    runtime_error("begin Range(0,MaxInt,MaxInt).Product; end.","E_OVERFLOW");
    for (const auto source:{"begin Sum(Arr(True,False)); end.","begin Arr('ab','cd').Product; end.","begin Arr(byte(1),byte(2)).Sum; end.","begin Writeln((new integer[1,2]).Average); end.","begin Sum(Arr(1,2),7); end.","begin var n:integer:=Arr(1,2).Product; end.","begin var n:BigInteger:=Arr(1bi,2bi).Average; end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions options; options.instruction_limit=100; options.allocation_limit=64;
    for (const auto method:{"Sum","Average","Product"}) error([&]{(void)run("begin SeqFill(MaxInt,1)."+std::string(method)+"; end.","",options);},"E_LIMIT");
    auto invalid=abc::compile("begin var a:=Arr(1,2).Sum; end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_aggregate) instruction.operand=99;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("begin var a:=Arr(1,2).Sum; var s:=Seq('ab'); end.");
    abc::Type strings=abc::Type::invalid;
    for (std::size_t i=0;i<invalid.types.size();++i) if (invalid.types[i].kind==abc::CompoundKind::sequence && invalid.types[i].element==abc::Type::string) strings=static_cast<abc::Type>(64+i);
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_aggregate) instruction.type=strings;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    try { (void)run("begin\nArr(MaxInt,1).Sum;\nend."); require(false,"Expected sum overflow"); }
    catch (const abc::Error& caught) { require(caught.code=="E_OVERFLOW" && caught.location.line==2 && std::string_view(caught.what())=="Integer overflow" && caught.russian=="Переполнение целого числа","Sum overflow retains both languages and the consuming source location"); }
    // Independent fixed-integer corpus tests Sum/Average/Product across signs.
    for (int a=-3;a<=3;++a) for (int b=-3;b<=3;++b) {
        const auto args=std::to_string(a)+","+std::to_string(b);
        result("begin var a:=Arr("+args+"); Writeln(a.Sum,' ',a.Product,' ',a.Average=("+std::to_string(a+b)+")/2); end.",std::to_string(a+b)+" "+std::to_string(a*b)+" True\n");
        result("begin var a:=Arr("+std::to_string(a)+"bi,"+std::to_string(b)+"bi); Writeln(a.Sum,' ',a.Product,' ',a.Average=("+std::to_string(a+b)+")/2); end.",std::to_string(a+b)+" "+std::to_string(a*b)+" True\n");
    }
}

void partial_sums_library() {
    result("begin var s:sequence of integer:=Arr(1,2,3,-4).PartialSum; Writeln(s.ToArray,' ',s.Sum,' ',s.Average); Writeln(PartialSum(Arr(1,2,3)).ToArray,' ',PABCSystem.PartialSum(Arr(2,3)).ToList); Writeln(Arr(0.25,0.5,0.75).PartialSum.ToArray,' ',Arr(1bi,2bi,3bi).PartialSum.ToArray); end.","[1,3,6,2] 12 3\n[1,3,6] [2,5]\n[0.25,0.75,1.5] [1,3,6]\n");
    result("begin var s:=Arr(1,2,3).PartialSum; Writeln(s.PartialSum.ToArray); foreach var x in s do foreach var y in s do Write(x,':',y,';'); Writeln; Writeln(s.ToArray,' ',s.ToArray); end.","[1,4,10]\n1:1;1:3;1:6;3:1;3:3;3:6;6:1;6:3;6:6;\n[1,3,6] [1,3,6]\n");
    result("begin var a:=Arr(1,2,3); var s:=a.PartialSum; a[0]:=9; Writeln(s.ToArray); var b:=s.ToArray; b[0]:=7; Writeln(s.First); foreach var x in Arr(1,2,3).PartialSum do begin Write(x,';'); end; Writeln; end.","[9,11,14]\n9\n1;3;6;\n");
    result("begin var a:=Arr(1,2,3); foreach var x in a.PartialSum do begin Write(x,';'); a[1]:=5; end; Writeln; var l:=new List<real>; l.Add(0.5); l.Add(0.25); Writeln(l.PartialSum.ToArray); end.","1;6;9;\n[0.5,0.75]\n");
    result("begin var a:array of integer; var s:=a.PartialSum; Writeln(s<>nil,' ',s.ElementAtOrDefault(-1)); Writeln((new integer[0]).PartialSum.Any,' ',(new BigInteger[0]).PartialSum.Average); end.","True 0\nFalse 0\n");
    result("begin var s:=Arr(MaxInt,1).PartialSum; Writeln(s.First,' ',s.Contains(MaxInt)); foreach var x in s do begin Writeln(x); break; end; end.","2147483647 True\n2147483647\n");
    result("uses School; begin Writeln(Range(1,3).PartialSum.MinMax); var a:=new List<integer>; a.Add(1); foreach var x in a.PartialSum do begin a.Add(2); Writeln(x); break; end; end.","(1,6)\n1\n");
    result("begin var p:=1bi shl 65535; var s:=Arr(p,p).PartialSum; Writeln(s.First=p); foreach var x in s do begin Writeln(x=p); break; end; end.","True\nTrue\n");
    for (const auto suffix:{"Last","Count","ToArray","Sum","Product","Average","ElementAt(1)"}) runtime_error("begin Arr(MaxInt,1).PartialSum."+std::string(suffix)+"; end.","E_OVERFLOW");
    runtime_error("begin var s:sequence of integer; s.PartialSum.Any; end.","E_NIL");
    runtime_error("begin var a:List<integer>:=nil; a.PartialSum.First; end.","E_NIL");
    runtime_error("begin var a:=new List<integer>; a.Add(1); foreach var x in a.PartialSum do a.Add(2); end.","E_MODIFIED");
    result("begin Writeln(Double.IsPositiveInfinity(Arr(1e308,1e308).PartialSum.Last));end.","True\n");
    runtime_error("begin var p:=1bi shl 65535; Arr(p,p).PartialSum.Count; end.","E_LIMIT");
    runtime_error("begin Range(MaxInt,MaxInt,1).PartialSum.Last; end.","E_OVERFLOW");
    for (const auto source:{"begin Arr(int64(1),int64(2)).PartialSum; end.","begin Arr('a','b').PartialSum; end.","begin PartialSum(Arr(1,2),7); end.","begin var s:sequence of real:=Arr(1,2).PartialSum; end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions options; options.allocation_limit=64; options.instruction_limit=500;
    require(run("begin var s:=SeqFill(MaxInt,1).PartialSum; Writeln(s.First,' ',s.ElementAt(2)); foreach var x in s do begin Writeln(x); break; end; end.","",options)=="1 3\n1\n","PartialSum streams huge inputs without materialization");
    error([&]{(void)run("begin SeqFill(MaxInt,1).PartialSum.ToArray; end.","",options);},"E_LIMIT");
    options={}; options.call_limit=4;
    error([&]{(void)run("begin var s:=Seq(1); for var i:=1 to 5 do s:=s.PartialSum; s.First; end.","",options);},"E_LIMIT");
    try { (void)run("begin var s:=Seq(1); for var i:=1 to 100000 do s:=s.PartialSum; end."); require(false,"Expected sequence composition limit"); }
    catch (const abc::Error& caught) { require(caught.code=="E_LIMIT" && std::string_view(caught.what())=="Sequence nesting limit exceeded" && caught.russian=="Превышена допустимая глубина последовательностей","Deep chains are rejected during composition, before enumeration or recursive destruction"); }
    auto invalid=abc::compile("begin var s:=Arr(1,2).PartialSum; end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_partial) instruction.operand=1;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("begin var s:=Arr(1,2).PartialSum; var a:=SeqFill(2,int64(1)); end.");
    abc::Type longs=abc::Type::invalid;
    for (std::size_t i=0;i<invalid.types.size();++i) if (invalid.types[i].kind==abc::CompoundKind::sequence && invalid.types[i].element==abc::Type::int64) longs=static_cast<abc::Type>(64+i);
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_partial) instruction.type=longs;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    const auto p=abc::compile("begin var a:=Arr(1,2); var s:=a.PartialSum; end.");
    abc::Type array=abc::Type::invalid,sequence=abc::Type::invalid;
    for (std::size_t i=0;i<p.types.size();++i) {
        if (p.types[i].kind==abc::CompoundKind::sequence) sequence=static_cast<abc::Type>(64+i);
        if (p.types[i].kind==abc::CompoundKind::array) array=static_cast<abc::Type>(64+i);
    }
    abc::Values values{p,1000}; const auto data=values.array(array,2); data->items[0]->value=std::int32_t{1}; data->items[1]->value=std::int32_t{2};
    const auto source=abc::sequence_create(values,sequence,data,abc::SequenceProvider::array);
    const auto partial=abc::sequence_partial(values,sequence,source),cursor=abc::sequence_begin(values,partial);
    require(!abc::sequence_known_length(cursor,{}).has_value(),"PartialSum does not expose a count that skips arithmetic");
    options={}; options.cancelled=[]{return true;};
    error([&]{(void)abc::sequence_resume(values,cursor,0,options);},"E_CANCELLED");
    require(values.sequence_depth==0,"Sequence depth guard unwinds after cancellation");
    options={};
    require(abc::sequence_resume(values,cursor,0,options) && abc::sequence_resume(values,cursor,0,options),"PartialSum resume is idempotent at its current position");
    require(std::get<std::int32_t>(abc::sequence_at(values,cursor,0,options))==1,"Repeated resume does not double a partial sum");
    require(abc::sequence_resume(values,cursor,1,options) && std::get<std::int32_t>(abc::sequence_at(values,cursor,1,options))==3,"PartialSum advances exactly once");
}

void sequence_slices_library() {
    result("begin var a:=Arr(1,2,3,4,5); Writeln(a.Take(3).ToArray,' ',Skip(a,2).ToList); Writeln(PABCSystem.TakeLast(a,2).ToArray,' ',a.SkipLast(2).ToArray,' ',a.SkipLast.ToArray); Writeln(a.Take(0).Any,' ',a.Take(-1).Count,' ',a.Skip(-1).ToArray,' ',a.TakeLast(-1).Any); end.","[1,2,3] [3,4,5]\n[4,5] [1,2,3] [1,2,3,4]\nFalse 0 [1,2,3,4,5] False\n");
    result("begin var a:=new List<string>; a.Add('ab'); a.Add('cd'); a.Add('ef'); Writeln(a.Skip(1).Take(1).Single,' ',a.TakeLast(2).ToArray,' ',a.SkipLast().ToList); Writeln(Seq(1bi,2bi,3bi).TakeLast(2).Sum,' ',Range('a','d').SkipLast.ToArray); end.","cd [cd,ef] [ab,cd]\n5 [a,b,c]\n");
    result("begin Writeln(Range(MaxInt,MaxInt,1).Take(1).Single); Writeln(Range(0,1,0.0).Take(0).Any,' ',Range(0,1,0.0).TakeLast(0).Count); Writeln(Range(0.0,2147483648,1).Take(0).Any); Writeln(Range(MaxInt-1,MaxInt,1).SkipLast(1).First); end.","2147483647\nFalse 0\nFalse\n2147483646\n");
    result("begin var nils:sequence of integer; var a:=nils.TakeLast(0); var b:=nils.SkipLast(1); Writeln(a<>nil,' ',a.Count,' ',b<>nil,' ',b.ElementAtOrDefault(-1)); Writeln(Seq(1,2).SkipLast(not(MaxInt)).ToArray); end.","True 0 True 0\n[1,2]\n");
    result("function Source:array of integer; begin Write('S'); Result:=Arr(1,2,3); end; function N:integer; begin Write('N'); Result:=2; end; begin Writeln(Take(Source,N).ToArray); end.","SN[1,2]\n");
    result("function Take(a:array of integer;n:integer):integer; begin Result:=77; end; begin Writeln(Take(Arr(1,2),1),' ',PABCSystem.Take(Arr(1,2),1).ToArray); end.","77 [1]\n");
    result("begin var s:=Range(1,3).Skip(1).TakeLast(2); foreach var x in s do foreach var y in s do Write(x,':',y,';'); Writeln; Writeln(s.ToArray,' ',s.ToArray); Writeln(Seq(1,2,3).PartialSum.Skip(1).Take(1).Single); end.","2:2;2:3;3:2;3:3;\n[2,3] [2,3]\n3\n");
    result("begin var a:=new List<integer>; a.Add(1); foreach var x in a.Take(1) do begin a.Add(2); Writeln(x); end; foreach var x in a.TakeLast(2) do begin a.Clear; Write(x,';'); end; Writeln; end.","1\n1;2;\n");
    result("type R=record x:integer; a:array of integer; end; begin var a:=new R[3]; var shared:=Arr(7); for var i:=0 to 2 do begin a[i].x:=i+1; a[i].a:=shared; end; foreach var v in a.TakeLast(2) do begin Write(v.x,' ',v.a[0],';'); a[2].x:=9; v.a[0]:=8; end; Writeln; Writeln(a[2].x); var b:=a.SkipLast(1).ToList; b[0].x:=77; Writeln(a[0].x,' ',b[1].x); end.","2 7;3 8;\n9\n1 2\n");
    result("begin var x:=Arr(1); var y:=Arr(2); var s:=Arr(x,y).Skip(1); Writeln(s.First=y); s.First[0]:=9; Writeln(y[0]); var text:string:=nil; Writeln(Seq(text,'ab').Take(1).Single=nil,' ',Seq(True,False).TakeLast(1).Single); end.","True\n9\nTrue False\n");
    for (const auto method:{"Take","Skip"}) runtime_error("begin var s:sequence of integer; var a:=s."+std::string(method)+"(0); end.","E_NIL");
    runtime_error("begin var s:sequence of integer; s.TakeLast(1).First; end.","E_NIL");
    runtime_error("begin var s:sequence of integer; s.SkipLast(0).Any; end.","E_NIL");
    runtime_error("begin Range(MaxInt,MaxInt,1).Skip(1).Any; end.","E_OVERFLOW");
    runtime_error("begin Range(MaxInt,MaxInt,1).TakeLast(1).First; end.","E_OVERFLOW");
    runtime_error("begin Range(MaxInt-1,MaxInt,1).SkipLast(1).Count; end.","E_OVERFLOW");
    runtime_error("begin Arr(MaxInt,1).PartialSum.Take(2).Count; end.","E_OVERFLOW");
    runtime_error("begin Range(0,1,0.0).Skip(0).Any; end.","E_RANGE");
    runtime_error("begin Seq(1,2).Skip(3).First; end.","E_EMPTY");
    runtime_error("begin var a:=new List<integer>; a.Add(1); foreach var x in a.Take(2) do a.Add(2); end.","E_MODIFIED");
    runtime_error("begin var a:=new List<integer>; a.Add(1); a.Add(2); a.Add(3); foreach var x in a.SkipLast(1) do a.Clear; end.","E_MODIFIED");
    for (const auto source:{"begin Seq(1,2).Take(1.0); end.","begin var n:int64:=1; Seq(1,2).Skip(n); end.","begin Take(Arr(1),1,2); end.","begin TakeLast(Arr(1)); end.","begin Skip(Arr(1)); end.","begin Writeln((new integer[1,2]).Take(1)); end.","begin var a:sequence of real:=Seq(1,2).Take(1); end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions options; options.instruction_limit=1000; options.allocation_limit=64;
    require(run("begin var s:=SeqFill(MaxInt,1); Writeln(s.Take(3).Sum,' ',s.SkipLast(1).First); Writeln(Range(0bi,1bi shl 100).Take(3).Sum); end.","",options)=="3 1\n3\n","Prefix slicing and bounded lookahead work on huge lazy inputs");
    options.instruction_limit=100000;
    require(run("begin Writeln(SeqFill(20000,7).TakeLast(3).ToArray); Writeln(SeqFill(20000,7).SkipLast(3).Count); Writeln(Seq(1,2,3).TakeLast(MaxInt).ToArray); end.","",options)=="[7,7,7]\n19997\n[1,2,3]\n","Tail buffers reuse cells and grow only to the actual retained values");
    options.instruction_limit=100;
    error([&]{(void)run("begin SeqFill(MaxInt,1).TakeLast(1).First; end.","",options);},"E_LIMIT");
    error([&]{(void)run("begin SeqFill(MaxInt,1).Skip(1000).First; end.","",options);},"E_LIMIT");
    error([&]{(void)run("begin SeqFill(MaxInt,1).SkipLast(1000).First; end.","",options);},"E_LIMIT");
    options={}; options.call_limit=3;
    error([&]{(void)run("begin var s:=Seq(1); for var i:=1 to 4 do s:=s.Skip(0); end.","",options);},"E_LIMIT");
    auto invalid=abc::compile("begin var s:=Seq(1,2).Take(1); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_slice) instruction.operand=99;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("begin var s:=Seq(1,2).Take(1); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_slice) instruction.type=abc::Type::integer;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    const auto p=abc::compile("begin var s:=Seq(1,2); end."); abc::Type sequence=abc::Type::invalid,array=abc::Type::invalid;
    for (std::size_t i=0;i<p.types.size();++i) { if (p.types[i].kind==abc::CompoundKind::sequence) sequence=static_cast<abc::Type>(64+i); if (p.types[i].kind==abc::CompoundKind::array) array=static_cast<abc::Type>(64+i); }
    abc::Values values{p,10000}; auto data=values.array(array,4); for (int i=0;i<4;++i) data->items[i]->value=std::int32_t{i+1};
    const auto source=abc::sequence_create(values,sequence,data,abc::SequenceProvider::array);
    options={}; auto slice=abc::sequence_slice(values,sequence,source,abc::SequenceSlice::take_last,2,options); auto cursor=abc::sequence_begin(values,slice);
    options.cancelled=[]{return true;}; error([&]{(void)abc::sequence_resume(values,cursor,0,options);},"E_CANCELLED");
    require(values.sequence_depth==0,"Slicing depth guard unwinds after cancellation");
    cursor=abc::sequence_begin(values,slice); options={};
    require(abc::sequence_resume(values,cursor,0,options) && abc::sequence_resume(values,cursor,0,options),"Buffered slice resume is idempotent");
    require(std::get<std::int32_t>(abc::sequence_at(values,cursor,0,options))==3,"TakeLast emits the buffered tail in source order");
    // Independent vector index ranges cover empty, negative, exact and oversized counts.
    const std::array<std::string_view,4> names={"Take","Skip","TakeLast","SkipLast"};
    for (int length=0;length<=6;++length) for (int count=-2;count<=8;++count) for (std::size_t method=0;method<names.size();++method) {
        const auto n=std::max(count,0); const auto first=method==1 ? std::min(n,length) : method==2 ? std::max(length-n,0) : 0;
        const auto last=method==0 ? std::min(n,length) : method==3 ? std::max(length-n,0) : length;
        std::string expected="["; for (int i=first;i<last;++i) { if(i!=first)expected+=","; expected+=std::to_string(i+1); } expected+="]\n";
        std::string input="new integer[0]"; if(length) { input="Arr(";for(int i=1;i<=length;++i){if(i!=1)input+=",";input+=std::to_string(i);}input+=")"; }
        result("begin var a:="+input+"; Writeln(a."+std::string(names[method])+"("+std::to_string(count)+").ToArray); end.",expected);
    }
}

void assertion_library() {
    result("begin Assert(True); Assert(2+2=4,'math'); PABCSystem.Assert(True,'file.pas',2); Assert(True,'message','file.pas'); Assert(True,'message','file.pas',2); Writeln('ok'); end.","ok\n");
    result("var calls:integer; function Message:string; begin Inc(calls); Result:='checked'; end; begin Assert(True,Message); Writeln(calls); end.","1\n");
    result("procedure Assert(value:boolean); begin Write('user'); end; begin Assert(False); PABCSystem.Assert(True); Writeln; end.","user\n");
    runtime_error("begin Assert(False); end.","E_ASSERT");
    runtime_error("begin Assert(False,'проверка'); end.","E_ASSERT");
    for(const auto source:{"begin Assert(1); end.","begin Assert(True,2); end.","begin Assert; end.","begin var a:=Assert(True); end."}) compile_error(source,"E_TYPE");
    auto program=abc::compile("function Condition:boolean; begin Write('C'); Result:=False; end;\nfunction Message:string; begin Write('M'); Result:='причина'; end;\nbegin Assert(Condition,Message); Write('after'); end.");
    std::istringstream input; std::ostringstream output;
    try { abc::execute(program,input,output); require(false,"Expected an assertion error"); }
    catch(const abc::Error& caught) { require(caught.code=="E_ASSERT" && caught.location.line==3 && std::string_view(caught.what())=="Assertion failed: причина" && caught.russian=="Проверка Assert не пройдена: причина" && output.str()=="CM","Assert evaluates arguments in order and stops with both languages at the call site"); }
    for(const auto source:{"begin Assert(False,'explicit.pas',42); end.","begin Assert(False,'message','explicit.pas',42); end."}) { try { (void)run(source); require(false,"Expected source-aware assertion failure"); } catch(const abc::Error& caught) { require(std::string_view(caught.what()).find("explicit.pas:42")!=std::string_view::npos && caught.russian.find("explicit.pas:42")!=std::string::npos,"Explicit assertion source context survives in both languages"); } }
}

void params_parameters_language() {
    result("function F(params values:array of integer):integer; begin Result:=values.Sum; end; var initial:integer:=F(1,2); begin Writeln(initial,' ',F,' ',F(),' ',F(1,2,3),' ',F(Arr(4,5))); end.","3 0 0 6 9\n");
    result("function F(first:integer;params values:array of integer):integer; begin Result:=first+values.Sum; end; begin Writeln(F(7),' ',F(7,1,2),' ',F(7,Arr(3,4))); end.","7 10 14\n");
    result("function Identity(params values:array of integer):array of integer; begin Result:=values; end; begin var a:=Arr(1,2); var b:=Identity(a); b[0]:=9; Writeln(a,' ',a=b,' ',Identity=nil,' ',Identity.Length); end.","[9,2] True False 0\n");
    result("function Missing(params values:array of string):boolean; begin Result:=values=nil; end; function Size(params values:array of string):integer; begin Result:=values.Length; end; begin var s:string:=nil; Writeln(Missing(nil),' ',Missing(),' ',Missing(s),' ',Size(s)); end.","False False False 1\n");
    result("function F(params values:array of real):real; begin Result:=values.Sum; end; function Rows(params values:array of array of integer):integer; begin Result:=values.Length; end; begin Writeln(F(1,2.5),' ',Rows(Arr(1,2)),' ',Rows(Arr(1),Arr(2))); end.","3.5 1 2\n");
    result("type R=record x:integer; end; function F(params values:array of R):array of R; begin Result:=values; end; begin var r:R; r.x:=1; var a:=F(r,r); r.x:=9; a[0].x:=7; Writeln(a[0].x,' ',a[1].x,' ',r.x); end.","7 1 9\n");
    result("function SumRow(params values:array of integer):integer; begin Result:=values.Sum; end; begin Writeln(Arr(Arr(1,2),Arr(3)).Select(SumRow).ToArray); end.","[3,3]\n");
    result("function Number(value:integer):integer; begin Write(value); Result:=value; end; function F(first:integer;params values:array of integer):integer; begin Result:=first+values.Sum; end; begin Writeln(F(Number(1),Number(2),Number(3))); end.","1236\n");
    result("function F(depth:integer;params values:array of integer):integer; begin if depth=0 then Result:=values.Sum else Result:=F(depth-1,values); end; begin Writeln(F(5,1,2,3)); end.","6\n");
    compile_error("function F(params values:array of integer):integer; begin Result:=values.Length; end; begin F(nil); end.","E_TYPE");
    for(const auto source:{"procedure P(params value:integer); begin end; begin end.","procedure P(params a:array[,] of integer); begin end; begin end.","procedure P(params a,b:array of integer); begin end; begin end.","procedure P(params a:array of integer;b:integer); begin end; begin end.","procedure P(a:integer:=2;params values:array of integer); begin end; begin end.","procedure P(a,b:integer;params values:array of integer); begin end; begin P(1); end.","procedure P(params values:array of integer); begin end; begin P('ab'); end.","procedure P(params values:array of int64); begin end; begin P(Arr(1,2)); end."}) compile_error(source,"E_TYPE");
    compile_error("procedure P(params values:array of integer:=nil); begin end; begin end.","E_UNSUPPORTED");
    std::string many="function F(params values:array of integer):integer; begin Result:=values.Sum; end; begin Writeln(F(";
    for(int i=1;i<=100;++i){if(i!=1)many+=",";many+=std::to_string(i);} many+=")); end."; result(many,"5050\n");
    auto invalid=abc::compile("function F(value:integer):integer; begin Result:=value; end; begin F(1); end.");invalid.routines[0].parameters[0].variadic=true;error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("function F(params values:array of integer):integer; begin Result:=values.Length; end; begin F(1); end.");invalid.routines[0].parameters[0].by_reference=true;error([&]{abc::verify(invalid);},"E_BYTECODE");
    for(int length=0;length<=10;++length){std::string source="function F(params values:array of integer):integer; begin Result:=values.Sum; end; begin Writeln(F(";for(int i=1;i<=length;++i){if(i!=1)source+=",";source+=std::to_string(i);}source+=")); end.";result(source,std::to_string(length*(length+1)/2)+"\n");}
}

void const_out_parameters_language() {
    result("procedure Add(const a,b:integer;out total:integer); begin total:=a+b; end; procedure Bump(out value:integer); begin Inc(value); end; begin var total:=10; Add(2,3,total); Writeln(total); Bump(total); Writeln(total); end.","5\n6\n");
    result("procedure P(out value:integer;copy:integer); begin value:=copy+1; end; procedure Forward(var value:integer); begin P(value,value); end; begin var a:=5; Forward(a); Writeln(a); end.","6\n");
    result("procedure Replace(out values:array of integer); begin values:=Arr(8,9); end; begin var a:=Arr(1); var alias:=a; Replace(a); Writeln(a,' ',alias); end.","[8,9] [1]\n");
    result("function Twice(const value:integer):integer; begin Result:=value*2; end; function Positive(const value:integer):boolean; begin Result:=value>0; end; begin Writeln(Seq(1,2,3).Select(Twice).ToArray,' ',Seq(1,2).All(Positive)); end.","[2,4,6] True\n");
    result("type R=record x:integer; a:array of integer; end; function Copy(const value:R):R; begin Result:=value; end; procedure AssignRecord(out value:R); begin value.x:=9; end; begin var r:R; r.x:=1; r.a:=Arr(2); var t:=Copy(r); t.x:=7; t.a[0]:=3; AssignRecord(r); Writeln(r.x,' ',t.x,' ',r.a[0]); end.","9 7 3\n");
    result("procedure Change(const values:array of integer;const list:List<integer>); begin var alias:=values; alias[0]:=4; list.Add(5); end; begin var a:=Arr(1); var list:=new List<integer>; Change(a,list); Writeln(a,' ',list); end.","[4] [5]\n");
    result("procedure P(const s:string;const r:real); begin var t:=s; SetLength(t,2); Writeln(s,' [',t,'] ',r); end; begin P('abcd',2); end.","abcd [ab] 2\n");
    for(const auto source:{"procedure P(const value:integer); begin value:=2; end; begin P(1); end.","procedure P(const value:integer); begin Inc(value); end; begin P(1); end.","procedure P(const value:string); begin SetLength(value,2); end; begin P('ab'); end.","procedure P(const value:string); begin value[1]:='x'; end; begin P('ab'); end.","procedure P(const values:array of integer); begin values[0]:=2; end; begin end.","type R=record x:integer; end; procedure P(const value:R); begin value.x:=2; end; begin end.","type R=record a:array of integer; end; procedure P(const value:R); begin value.a[0]:=2; end; begin end.","procedure Change(var value:integer); begin end; procedure P(const value:integer); begin Change(value); end; begin end.","procedure Change(out value:integer); begin end; procedure P(const values:array of integer); begin Change(values[0]); end; begin end.","procedure P(const value:integer); begin for value:=1 to 2 do Writeln(value); end; begin end.","procedure P(const value:integer); begin foreach value in Arr(1,2) do Writeln(value); end; begin end.","procedure P(const value:integer:=2); begin end; begin end.","procedure P(out value:integer:=2); begin end; begin end.","procedure P(out value:integer); begin value:=2; end; begin P(1); end.","procedure P(out value:integer); begin value:=2; end; begin var a:int64; P(a); end."}) compile_error(source,"E_TYPE");
}

void sequence_flatmap_library() {
    result("var calls:integer; function Parts(value:integer):array of integer; begin Inc(calls); Result:=Arr(value,value+10); end; begin var s:=Seq(1,2).SelectMany(Parts); Writeln(calls); Writeln(s.Take(3).ToArray,' ',calls); Writeln(s.First,' ',calls); Writeln(s.Count,' ',calls); end.","0\n[1,11,2] 2\n1 3\n4 5\n");
    result("function Parts(value,index:integer):sequence of integer; begin Result:=SeqFill(index,value); end; begin var s:=SelectMany(Arr(5,6,7),Parts); Writeln(s.ToArray,' ',s.ToArray); Writeln((new integer[0]).SelectMany(Parts).Count); end.","[6,7,7] [6,7,7]\n0\n");
    result("function Chars(value:string):string; begin Result:=value; end; function Codes(value:integer):List<integer>; begin Result:=new List<integer>; Result.Add(value); Result.Add(value+1); end; begin var s:='ab'; Writeln(PABCSystem.SelectMany(Seq(s,'cd'),Chars).ToArray); Writeln(Seq(1,3).SelectMany(Codes).ToList); end.","[a,b,c,d]\n[1,2,3,4]\n");
    result("function Inner(value:integer):sequence of integer; begin Result:=Seq(value,value+10); end; function Outer(value:integer):sequence of integer; begin Result:=Seq(value,value+1).SelectMany(Inner); end; begin Writeln(Seq(1,3).SelectMany(Outer).ToArray); end.","[1,11,2,12,3,13,4,14]\n");
    result("function Parts(value:integer):sequence of integer; begin Result:=Seq(value,value+1); end; begin var s:=Seq(1,3).SelectMany(Parts); foreach var x in s do foreach var y in s.Take(1) do Write(x,':',y,';'); Writeln; end.","1:1;2:1;3:1;4:1;\n");
    result("type R=record x:integer; a:array of integer; end; function Parts(value:R):array of R; begin Result:=Arr(value,value); end; begin var r:R; r.x:=1; r.a:=Arr(2); var s:=Seq(r).SelectMany(Parts); r.x:=9; r.a[0]:=3; var a:=s.ToArray; a[0].x:=7; Writeln(a[0].x,' ',a[1].x,' ',r.x,' ',a[1].a[0]); end.","7 1 9 3\n");
    result("function Parts(value:integer):sequence of integer; begin Result:=nil; end; begin var s:=Seq(1).SelectMany(Parts); Writeln(s<>nil,' ',s.Take(0).Any); end.","True False\n");
    result("function Parts(value:integer):sequence of integer; begin Result:=Seq(value); end; begin Writeln(Range(MaxInt,MaxInt,1).SelectMany(Parts).Take(1).Single); end.","2147483647\n");
    result("var a:array of integer; function Parts(value:integer):array of integer; begin Result:=a; end; begin a:=Arr(1,2); foreach var x in Seq(0).SelectMany(Parts) do begin Write(x,';'); a[1]:=3; end; Writeln; end.","1;3;\n");
    runtime_error("function Parts(value:integer):sequence of integer; begin Result:=nil; end; begin Seq(1).SelectMany(Parts).First; end.","E_NIL");
    runtime_error("function Parts(value:integer):array of integer; begin Result:=nil; end; begin Seq(1).SelectMany(Parts).First; end.","E_NIL");
    runtime_error("function Parts(value:integer):sequence of integer; begin Result:=Seq(value); end; begin var s:sequence of integer; var a:=s.SelectMany(Parts); end.","E_NIL");
    runtime_error("function Parts(value:integer):sequence of integer; begin Result:=Seq(value); end; begin Range(MaxInt,MaxInt,1).SelectMany(Parts).Count; end.","E_OVERFLOW");
    runtime_error("var a:List<integer>; function Parts(value:integer):List<integer>; begin Result:=a; end; begin a:=new List<integer>; a.Add(1); foreach var x in Seq(0).SelectMany(Parts) do a.Add(2); end.","E_MODIFIED");
    for(const auto source:{"function F(value:integer):integer; begin Result:=value; end; begin Seq(1).SelectMany(F); end.","function F(value:integer):array[,] of integer; begin Result:=new integer[1,2]; end; begin Seq(1).SelectMany(F); end.","function F(var value:integer):sequence of integer; begin Result:=Seq(value); end; begin Seq(1).SelectMany(F); end.","function F(value:integer;index:int64):sequence of integer; begin Result:=Seq(value); end; begin Seq(1).SelectMany(F); end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions options; options.allocation_limit=80; options.instruction_limit=1000;
    require(run("function Huge(value:integer):sequence of BigInteger; begin Result:=Range(0bi,1bi shl 100); end; begin Writeln(Seq(1).SelectMany(Huge).Take(3).ToArray); end.","",options)=="[0,1,2]\n","SelectMany streams a huge lazy inner source");
    options={}; options.instruction_limit=100;
    error([&]{(void)run("function Empty(value:integer):sequence of integer; begin Result:=SeqFill(0,1); end; begin SeqFill(MaxInt,1).SelectMany(Empty).First; end.","",options);},"E_LIMIT");
    options={}; std::size_t polls=0; options.cancelled=[&]{return ++polls>100;};
    error([&]{(void)run("function Empty(value:integer):sequence of integer; begin Result:=SeqFill(0,1); end; begin SeqFill(10000,1).SelectMany(Empty).First; end.","",options);},"E_CANCELLED");
    auto invalid=abc::compile("function F(value:integer):sequence of integer; begin Result:=Seq(value); end; begin Seq(1).SelectMany(F); end."); for(auto& instruction:invalid.code) if(instruction.op==abc::Op::sequence_flatmap) instruction.op=abc::Op::sequence_select; error([&]{abc::verify(invalid);},"E_BYTECODE");
}

void sequence_predicate_library() {
    result("var calls:integer; function Even(value:integer):boolean; begin Inc(calls); Result:=value mod 2=0; end; begin var s:=Range(1,4); Writeln(s.Any(Even),' ',calls); Writeln(s.All(Even),' ',calls); Writeln(s.Count(Even),' ',calls); Writeln(s.First(Even),' ',calls); Writeln(s.Last(Even),' ',calls); Writeln(Seq(1,2,3).Single(Even),' ',calls); Writeln(Seq(1,3).SingleOrDefault(Even),' ',calls); end.","True 2\nFalse 3\n2 7\n2 9\n4 13\n2 16\n0 18\n");
    result("function Yes(value:integer):boolean; begin Result:=True; end; function No(value:integer):boolean; begin Result:=False; end; begin var a:=new integer[0]; Writeln(a.Any(Yes),' ',a.All(No),' ',a.Count(Yes),' ',a.FirstOrDefault(Yes),' ',a.LastOrDefault(Yes),' ',a.SingleOrDefault(Yes)); Writeln(Any(Seq(1),Yes),' ',All(Arr(2,4),Yes),' ',Count(Arr(1,2,3),No),' ',PABCSystem.First(Seq(3),Yes)); end.","False True 0 0 0 0\nTrue True 0 3\n");
    result("function Letter(value:char):boolean; begin Result:=value='b'; end; function Text(value:string):boolean; begin Result:=value='ab'; end; begin Writeln('abc'.Any(Letter),' ','abc'.First(Letter),' ','abc'.Single(Letter),' ',Ord(''.LastOrDefault(Letter))); Writeln(Seq('ab','cd').First(Text),' ',(new string[0]).FirstOrDefault(Text)=nil); end.","True b b 0\nab True\n");
    result("type R=record x:integer; s:string; end; function Match(value:R):boolean; begin value.x:=99; Result:=True; end; begin var r:R; r.x:=2; var a:=Arr(r); var b:=a.Single(Match); b.x:=7; Writeln(a[0].x,' ',b.x,' ',(new R[0]).FirstOrDefault(Match).s=nil); end.","2 7 True\n");
    result("function Yes(value:integer):boolean; begin Result:=True; end; function No(value:integer):boolean; begin Result:=False; end; begin Writeln(Range(MaxInt,MaxInt,1).Any(Yes),' ',Range(MaxInt,MaxInt,1).All(No),' ',Range(MaxInt,MaxInt,1).First(Yes)); end.","True False 2147483647\n");
    result("function Even(value:integer):boolean; begin Result:=value mod 2=0; end; function Outer(value:integer):boolean; begin Result:=Seq(value).Any(Even); end; begin Writeln(Seq(1,2,3).Count(Outer)); end.","1\n");
    result("var calls:integer; function Square(value:integer):integer; begin Inc(calls); Result:=value*value; end; function Wide(value:integer):int64; begin Result:=int64(value)*1000000000; end; function Fraction(value:integer):real; begin Result:=value/2; end; begin Writeln(Range(1,3).Sum(Square),' ',calls); Writeln(Average(Arr(1,2,3),Fraction),' ',PABCSystem.Sum(Arr(1,2,3),Wide)); Writeln((new integer[0]).Sum(Square),' ',calls); end.","14 3\n1 6000000000\n0 3\n");
    result("function Any(a:array of integer):integer; begin Result:=77; end; function Yes(value:integer):boolean; begin Result:=True; end; begin Writeln(Any(Arr(1)),' ',PABCSystem.Any(Arr(1),Yes)); end.","77 True\n");
    for (const auto method:{"First","Last","Single"}) runtime_error("function No(value:integer):boolean; begin Result:=False; end; begin Seq(1,2)."+std::string(method)+"(No); end.","E_EMPTY");
    for (const auto method:{"Single","SingleOrDefault"}) runtime_error("function Yes(value:integer):boolean; begin Result:=True; end; begin Seq(1,2)."+std::string(method)+"(Yes); end.","E_MANY");
    for (const auto method:{"Any","All","Count","FirstOrDefault","LastOrDefault","SingleOrDefault"}) runtime_error("function Yes(value:integer):boolean; begin Result:=True; end; begin var a:sequence of integer; a."+std::string(method)+"(Yes); end.","E_NIL");
    runtime_error("function Yes(value:integer):boolean; begin Result:=True; end; begin Range(MaxInt,MaxInt,1).All(Yes); end.","E_OVERFLOW");
    runtime_error("function No(value:integer):boolean; begin Result:=False; end; begin Range(MaxInt,MaxInt,1).Count(No); end.","E_OVERFLOW");
    runtime_error("function CopyValue(value:integer):integer; begin Result:=value; end; begin Seq(MaxInt,1).Sum(CopyValue); end.","E_OVERFLOW");
    runtime_error("function CopyValue(value:integer):integer; begin Result:=value; end; begin var a:=new integer[0]; a.Average(CopyValue); end.","E_EMPTY");
    for(const auto source:{"function F(value:integer):integer; begin Result:=1; end; begin Seq(1).All(F); end.","function F(value:integer;index:integer):boolean; begin Result:=True; end; begin Seq(1).Any(F); end.","function F(var value:integer):boolean; begin Result:=True; end; begin Seq(1).Count(F); end.","function F(value:real):boolean; begin Result:=True; end; begin Seq(1).First(F); end.","begin Seq(1).All; end.","begin Seq(1).Any(Abs); end.","function F(value:integer):BigInteger; begin Result:=value; end; begin Seq(1).Sum(F); end.","function F(value,index:integer):integer; begin Result:=value; end; begin Seq(1).Average(F); end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions options; options.instruction_limit=100;
    error([&]{(void)run("function No(value:integer):boolean; begin Result:=False; end; begin SeqFill(MaxInt,1).Any(No); end.","",options);},"E_LIMIT");
    options={}; options.call_limit=8;
    error([&]{(void)run("function F(value:integer):boolean; begin if value=0 then Result:=True else Result:=Seq(value-1).Any(F); end; begin Seq(20).Any(F); end.","",options);},"E_LIMIT");
    auto invalid=abc::compile("function Yes(value:integer):boolean; begin Result:=True; end; begin Seq(1).Any(Yes); end.");for(auto& instruction:invalid.code) if(instruction.op==abc::Op::sequence_predicate) instruction.operand=(99U<<8); error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("function Yes(value:integer):boolean; begin Result:=True; end; begin Seq(1).Any(Yes); end.");for(auto& instruction:invalid.code) if(instruction.op==abc::Op::sequence_predicate) instruction.operand=255; error([&]{abc::verify(invalid);},"E_BYTECODE");
    for(const auto source:{"function No(value:integer):boolean; begin Result:=False; end; begin Seq(1).First(No); end.","function Yes(value:integer):boolean; begin Result:=True; end; begin Seq(1,2).Single(Yes); end."}) { try { (void)run(source); require(false,"Expected a matching-element diagnostic"); } catch(const abc::Error& caught) { require(std::string_view(caught.what()).find("matching element")!=std::string_view::npos && caught.russian.find("подходящ")!=std::string::npos,"Predicate query diagnostics distinguish matching elements in both languages"); } }
}

void sequence_callbacks_library() {
    result("type R=record Select:integer; Where:integer; end; begin var r:R; r.Select:=2; r.Where:=3; Writeln(r.Select,' ',r.Where); end.","2 3\n");
    result("function Select(a:array of integer):integer; begin Result:=99; end; function F(value:integer):integer; begin Result:=value+1; end; begin Writeln(Select(Arr(1)),' ',PABCSystem.Select(Arr(1),F).Single); end.","99 2\n");
    result("function Indexed(value,index:integer):integer; begin Result:=value+index*10; end; function OddIndex(value,index:integer):boolean; begin Result:=index mod 2=1; end; begin var s:=Range(1,5).Where(OddIndex).Select(Indexed); Writeln(s.ToArray,' ',s.ToArray); Writeln(Select(Arr(3,3,3),Indexed).ToArray); end.","[2,14] [2,14]\n[3,13,23]\n");
    compile_error("function F(value:integer;index:int64):integer; begin Result:=value; end; begin Seq(1).Select(F); end.","E_TYPE");
    compile_error("function F(value:integer;var index:integer):boolean; begin Result:=True; end; begin Seq(1).Where(F); end.","E_TYPE");
    result("var calls:integer; function Twice(value:integer):integer; begin Inc(calls); Result:=2*value; end; function Even(value:integer):boolean; begin Result:=value mod 2=0; end; begin var s:=Range(1,4).Select(Twice).Where(Even); Writeln(calls); Writeln(s.First,' ',calls); Writeln(s.ToArray,' ',calls); Writeln(s.Count,' ',calls); Writeln(3+Seq(1,2).Select(Twice).Sum*2,' ',calls); end.","0\n2 1\n[2,4,6,8] 5\n4 9\n15 11\n");
    result("function Positive(value:integer):boolean; begin Result:=value>0; end; function TextValue(value:integer):string; begin Result:=IntToStr(value); end; function CodeValue(value:char):integer; begin Result:=Ord(value); end; begin Writeln(Select(Arr(1,2),TextValue).ToList); Writeln(PABCSystem.Where(Arr(-1,0,2,3),Positive).ToArray); Writeln('ab'.Select(CodeValue).ToArray,' ',Seq(-1,2).Where(Positive).Single); end.","[1,2]\n[2,3]\n[97,98] 2\n");
    result("function Twice(value:integer):integer; begin Result:=value*2; end; function Outer(value:integer):integer; begin Result:=Seq(value,value+1).Select(Twice).Sum; end; function Run(value:integer):integer; begin var saved:=value; Result:=Seq(1,2).Select(Outer).Sum+saved; end; begin Writeln(Run(100)); end.","116\n");
    result("function Factorial(value:integer):integer; begin if value=0 then Result:=1 else Result:=value*Factorial(value-1); end; begin Writeln(Range(0,5).Select(Factorial).ToArray); end.","[1,1,2,6,24,120]\n");
    result("var factor:integer:=2; function Scale(value:integer):integer; begin Result:=value*factor; end; begin var s:=Seq(1,2).Select(Scale); factor:=3; Writeln(s.ToArray); factor:=4; Writeln(s.ToArray); end.","[3,6]\n[4,8]\n");
    result("function Pair(value:integer):sequence of integer; begin Result:=Seq(value,value+1); end; begin var s:=Seq(1,2).Select(Pair); Writeln(s.First.ToArray,' ',s.Last.ToArray); end.","[1,2] [2,3]\n");
    result("type R=record x:integer; a:array of integer; end; function Edit(value:R):R; begin value.x:=value.x+10; value.a[0]:=value.a[0]+1; Result:=value; end; function Keep(value:R):boolean; begin value.x:=99; Result:=True; end; begin var r:R; r.x:=1; r.a:=Arr(2); var a:=Arr(r); var b:=a.Select(Edit).Where(Keep).ToArray; Writeln(a[0].x,' ',b[0].x,' ',r.a[0]); b[0].x:=7; Writeln(a[0].x,' ',b[0].x); end.","1 11 3\n1 7\n");
    result("var calls:integer; function F(value:integer):integer; begin Inc(calls); Result:=value; end; function No(value:integer):boolean; begin Inc(calls); Result:=False; end; begin Writeln(Range(MaxInt,MaxInt,1).Select(F).Take(1).Single,' ',calls); Writeln(Seq(1,2).Select(F).Take(0).Count,' ',Seq(1,2).Where(No).Take(0).Count,' ',calls); Writeln((new integer[0]).Select(F).Count,' ',calls); Writeln(Seq(1,2).Where(No).DefaultIfEmpty(9).Single,' ',calls); end.","2147483647 1\n0 0 1\n0 1\n9 3\n");
    result("var a:List<integer>; function Change(value:integer):integer; begin a.Add(2); Result:=value; end; begin a:=new List<integer>; a.Add(1); Writeln(a.Select(Change).Take(1).Single,' ',a.Count); end.","1 2\n");
    result("function Even(value:integer):boolean; begin Result:=value mod 2=0; end; begin var s:=Range(1,4).Where(Even); foreach var x in s do foreach var y in s do Write(x,':',y,';'); Writeln; end.","2:2;2:4;4:2;4:4;\n");
    result("function F(value:integer):integer; begin Write(value); Result:=value+1; end; begin Write('A'); Writeln(Seq(1,2).Select(F).Sum,'Z'); end.","A125Z\n");
    for(const auto source:{"function F(value:integer):integer; begin Result:=value; end; begin var s:sequence of integer; var a:=s.Select(F); end.","function F(value:integer):boolean; begin Result:=True; end; begin var s:sequence of integer; var a:=s.Where(F); end."}) runtime_error(source,"E_NIL");
    runtime_error("function F(value:integer):integer; begin Result:=10 div value; end; begin Seq(0).Select(F).First; end.","E_DIV_ZERO");
    runtime_error("var a:List<integer>; function F(value:integer):integer; begin a.Add(2); Result:=value; end; begin a:=new List<integer>; a.Add(1); a.Select(F).Count; end.","E_MODIFIED");
    runtime_error("var a:List<integer>; function F(value:integer):boolean; begin a.Add(2); Result:=False; end; begin a:=new List<integer>; a.Add(1); a.Where(F).First; end.","E_MODIFIED");
    runtime_error("function F(value:integer):integer; begin Result:=value; end; begin Range(MaxInt,MaxInt,1).Select(F).Count; end.","E_OVERFLOW");
    for(const auto source:{"function F(value:real):integer; begin Result:=1; end; begin Seq(1).Select(F); end.","function F(var value:integer):integer; begin Result:=value; end; begin Seq(1).Select(F); end.","procedure F(value:integer); begin end; begin Seq(1).Select(F); end.","function F(value:integer):integer; begin Result:=1; end; begin Seq(1).Where(F); end.","function F(x,y,z:integer):integer; begin Result:=x+y+z; end; begin Seq(1).Select(F); end.","begin Seq(True).Select(Abs); end.","begin Seq(1).Select; end.","function F(value:integer):integer; begin Result:=value; end; begin var F:=1; Seq(1).Select(F); end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions options; options.instruction_limit=100;
    error([&]{(void)run("function F(value:integer):integer; begin while True do Inc(value); Result:=value; end; begin Seq(1).Select(F).First; end.","",options);},"E_LIMIT");
    options={}; options.call_limit=8;
    error([&]{(void)run("function F(value:integer):integer; begin if value=0 then Result:=0 else Result:=Seq(value-1).Select(F).First+1; end; begin Seq(20).Select(F).First; end.","",options);},"E_LIMIT");
    options={}; std::size_t polls=0; options.cancelled=[&]{return ++polls>100;};
    error([&]{(void)run("function F(value:integer):boolean; begin Result:=False; end; begin SeqFill(10000,1).Where(F).First; end.","",options);},"E_CANCELLED");
    auto invalid=abc::compile("function F(value:integer):integer; begin Result:=value; end; begin Seq(1).Select(F); end.");
    for(auto& instruction:invalid.code) if(instruction.op==abc::Op::sequence_select) instruction.operand=(instruction.operand&~std::size_t{255})|255U; error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("function F(value:integer):integer; begin Result:=value; end; begin Seq(1).Select(F); end."); for(auto& instruction:invalid.code) if(instruction.op==abc::Op::sequence_select) instruction.op=abc::Op::sequence_where; error([&]{abc::verify(invalid);},"E_BYTECODE");
    try { (void)run("function F(value:integer):integer;\nbegin Result:=1 div value; end;\nbegin Seq(0).Select(F).First; end."); require(false,"Expected a callback error"); } catch(const abc::Error& caught) { require(caught.code=="E_DIV_ZERO" && caught.location.line==2 && !caught.russian.empty(),"Callback errors retain the failing function location and both languages"); }
}

void sequence_tools_library() {
    result("begin var a:=Arr(1,2,3); var s:=a.AsEnumerable; Writeln(s.Reverse.ToArray,' ',a); Writeln(Reverse(s).ToList,' ',PABCSystem.Reverse(s).ToArray); Reverse(a); Writeln(a); var b:=new List<integer>; b.Add(1); b.Add(2); b.Reverse; Writeln(b,' ',b.AsEnumerable.Reverse.ToArray); Writeln('abcd'.Reverse.ToArray); end.","[3,2,1] [1,2,3]\n[3,2,1] [3,2,1]\n[3,2,1]\n[2,1] [1,2]\n[d,c,b,a]\n");
    result("begin var a:=new List<integer>; a.Add(1); a.Add(2); foreach var x in a.AsEnumerable.Reverse do begin Write(x,';'); a.Clear; end; Writeln; var s:=Seq(1,2).Reverse; Writeln(s.ToArray,' ',s.ToArray); end.","2;1;\n[2,1] [2,1]\n");
    result("begin var a:=Arr(1,2); var s:=a.AsEnumerable.Reverse; a[0]:=3; Writeln(s.ToArray); a[0]:=4; Writeln(s.ToArray); end.","[2,3]\n[2,4]\n");
    result("type R=record x:integer; a:array of integer; end; begin var a:=new R[2]; a[0].x:=1; a[1].x:=2; a[0].a:=Arr(9); a[1].a:=a[0].a; foreach var r in a.AsEnumerable.Reverse do begin Write(r.x,' ',r.a[0],';'); a[0].x:=7; r.a[0]:=8; end; Writeln; end.","2 9;1 8;\n");
    result("begin Writeln((new integer[0]).DefaultIfEmpty.ToArray,' ',DefaultIfEmpty(Seq(1,2),9).ToArray); Writeln(''.DefaultIfEmpty('x').Single,' ',Ord(''.DefaultIfEmpty.Single)); Writeln((new string[0]).DefaultIfEmpty.Single=nil); Writeln((new (integer,string)[0]).DefaultIfEmpty.Single=nil); end.","[0] [1,2]\nx 0\nTrue\nTrue\n");
    result("type R=record x:integer; s:string; a:array of integer; end; begin var r:=(new R[0]).DefaultIfEmpty.Single; Writeln(r.x,' ',r.s=nil,' ',r.a=nil); var value:R; value.x:=7; value.a:=Arr(1); var s:=(new R[0]).DefaultIfEmpty(value); value.x:=9; value.a[0]:=2; Writeln(s.First.x,' ',s.First.a[0]); end.","0 True True\n7 2\n");
    result("function Source:sequence of integer; begin Write('S'); Result:=Seq(1); end; function Fallback:integer; begin Write('D'); Result:=9; end; begin Writeln(Source.DefaultIfEmpty(Fallback).ToArray); end.","SD[1]\n");
    result("begin var a:=new List<integer>; var s:=a.DefaultIfEmpty(9); a.Add(1); Writeln(s.ToArray); a.Clear; Writeln(s.ToArray,' ',s.ToArray); end.","[1]\n[9] [9]\n");
    result("begin var a:sequence of integer; var b:=a.AsEnumerable; var c:array of integer; Writeln(a=nil,' ',b=nil,' ',c.AsEnumerable=nil); var s:=Seq(1); Writeln(s=s.AsEnumerable); end.","True True True\nTrue\n");
    result("begin Writeln(Seq(1,2).SequenceEqual(Arr(1,2)),' ',SequenceEqual(Arr(1,2),Seq(1,3)),' ',Seq(1).SequenceEqual(Seq(1,2)),' ',Seq(1,2).SequenceEqual(Seq(1))); Writeln('abcd'.SequenceEqual('abcd'),' ',SequenceEqual('abcd','abce'),' ',Seq('a','b').SequenceEqual('ab')); Writeln((new integer[0]).SequenceEqual(new integer[0])); end.","True False False False\nTrue False True\nTrue\n");
    result("type R=record x:integer; a:array of integer; end; begin var a:R; a.x:=1; a.a:=Arr(2); var b:=a; Writeln(Seq(a).SequenceEqual(Seq(b))); b.a:=Arr(2); Writeln(Seq(a).SequenceEqual(Seq(b))); Writeln(Seq((1,'ab')).SequenceEqual(Seq((1,'ab')))); end.","True\nFalse\nTrue\n");
    result("begin Writeln(Range(MaxInt,MaxInt,1).SequenceEqual(Seq(0))); Writeln(Range(MaxInt,MaxInt,1).SequenceEqual(new integer[0])); Writeln(Range(MaxInt,MaxInt,1).DefaultIfEmpty(0).First); Writeln(Range(0,1,0.0).Reverse.Take(0).Count); end.","False\nFalse\n2147483647\n0\n");
    for(const auto source:{"begin var a:sequence of integer; var b:=a.Reverse; end.","begin var a:sequence of integer; Seq(1).SequenceEqual(a); end.","begin var a:sequence of integer; a.SequenceEqual(Seq(1)); end."}) runtime_error(source,"E_NIL");
    runtime_error("begin var a:sequence of integer; var b:=a.DefaultIfEmpty; end.","E_ARGUMENT");
    runtime_error("begin Range(MaxInt,MaxInt,1).Reverse.First; end.","E_OVERFLOW");
    runtime_error("begin Range(MaxInt,MaxInt,1).DefaultIfEmpty.Count; end.","E_OVERFLOW");
    runtime_error("begin Seq(MaxInt).SequenceEqual(Range(MaxInt,MaxInt,1)); end.","E_OVERFLOW");
    runtime_error("begin var a:=new real[0]; a.SequenceEqual(Range(0,1,0.0)); end.","E_RANGE");
    runtime_error("begin var a:=new List<integer>; a.Add(1); foreach var x in a.DefaultIfEmpty do a.Add(2); end.","E_MODIFIED");
    for(const auto source:{"begin Seq(1).Reverse(1); end.","begin Seq(1).SequenceEqual(Seq(1.0)); end.","begin Seq(1).SequenceEqual; end.","begin Seq(1).DefaultIfEmpty(1.5); end.","begin Seq(1).DefaultIfEmpty(1,2); end.","begin AsEnumerable(1); end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions options; options.allocation_limit=80; options.instruction_limit=1000;
    require(run("begin Writeln(SeqFill(MaxInt,1).DefaultIfEmpty.Take(3).Sum,' ',SeqFill(MaxInt,1).SequenceEqual(Seq(2))); end.","",options)=="3 False\n","DefaultIfEmpty streams and SequenceEqual stops at the first mismatch");
    options={}; options.allocation_limit=32;
    error([&]{(void)run("begin SeqFill(100,1).Reverse.First; end.","",options);},"E_LIMIT");
    options={}; options.instruction_limit=100;
    error([&]{(void)run("begin SeqFill(1000,1).SequenceEqual(SeqFill(1000,1)); end.","",options);},"E_LIMIT");
    options={}; options.call_limit=3;
    error([&]{(void)run("begin var s:=Seq(1); for var i:=1 to 4 do s:=s.DefaultIfEmpty; end.","",options);},"E_LIMIT");
    for(const auto [source,opcode]:{std::pair{"begin var s:=Seq(1).DefaultIfEmpty; end.",abc::Op::sequence_default},{"begin Seq(1).SequenceEqual(Seq(2)); end.",abc::Op::sequence_equal}}) { auto invalid=abc::compile(source);for(auto& instruction:invalid.code) if(instruction.op==opcode) instruction.operand=1; error([&]{abc::verify(invalid);},"E_BYTECODE"); }
    auto invalid=abc::compile("begin Seq(1).Reverse; end.");for(auto& instruction:invalid.code) if(instruction.op==abc::Op::sequence_slice) instruction.operand=static_cast<std::size_t>(abc::SequenceSlice::default_if_empty); error([&]{abc::verify(invalid);},"E_BYTECODE");
    for(int left=0;left<=6;++left) for(int right=0;right<=6;++right) result("begin Writeln(Range(1,"+std::to_string(left)+").SequenceEqual(Range(1,"+std::to_string(right)+"))); end.",left==right ? "True\n" : "False\n");
}

void string_sequence_library() {
    result("begin var s:sequence of char:='Я🌍x'; Writeln(s.Count,' ',s.First,' ',s.Last); var a:=s.ToArray; Writeln(Ord(a[1]),' ',Ord(a[2])); Writeln('abcd'.Take(2).ToArray,' ','abcd'.Skip(2).ToList,' ',TakeLast('abcd',2).ToArray); end.","4 Я x\n55356 57101\n[a,b] [c,d] [c,d]\n");
    result("function F(s:sequence of char):integer; begin Result:=s.Count; end; function TextValue:string; begin Result:='ab'; end; begin Writeln(F('abc'),' ',TextValue.ToArray,' ',Count('')); Writeln('abc'.First,' ','abc'.LastOrDefault,' ',Ord(''.FirstOrDefault),' ',Ord(ElementAtOrDefault('ab',9))); Writeln(Contains('abc','b'),' ','abc'.Contains('d'),' ',Any('')); end.","3 [a,b] 0\na c 0 0\nTrue False False\n");
    result("begin var text:string:='abc'; var s:sequence of char:=text; text[1]:='X'; Writeln(s.ToArray,' ',text,' ',s.ToArray); var t:=s; Writeln(s=t); end.","[a,b,c] Xbc [a,b,c]\nTrue\n");
    result("begin Writeln('ab'.Concat('cd').ToArray,' ',('ab'+Range('c','d')).ToArray,' ',(Range('a','b')+'cd').ToArray); Writeln(Concat('ab','cd'),' ',Concat('ab',Range('c','d')).ToArray); Writeln('ab'.SkipLast.ToArray,' ',Ord(''.SingleOrDefault)); end.","[a,b,c,d] [a,b,c,d] [a,b,c,d]\nabcd [a,b,c,d]\n[a] 0\n");
    result("begin var text:string:=nil; var s:sequence of char:=text; Writeln(s=nil,' ',Length(text),' ',TakeLast(text,0).Count,' ',s.TakeLast(0).Any); end.","True 0 0 False\n");
    result("begin var text:=#55296'Я'#56320; var s:sequence of char:=text; foreach var x in s do foreach var y in s do Write(Ord(x),':',Ord(y),';'); Writeln; end.","55296:55296;55296:1071;55296:56320;1071:55296;1071:1071;1071:56320;56320:55296;56320:1071;56320:56320;\n");
    for (const auto source:{"begin var s:string:=nil; s.Any; end.","begin var s:string:=nil; s.ToArray; end.","begin var s:string:=nil; s.Take(0); end.","begin var s:string:=nil; s.TakeLast(1).First; end.","begin var s:string:=nil; Seq('a').Concat(s); end."}) runtime_error(source,"E_NIL");
    runtime_error("begin Writeln('ab'.Single); end.","E_MANY"); runtime_error("begin Writeln(''.First); end.","E_EMPTY");
    for (const auto source:{"begin var s:sequence of integer:='ab'; end.","begin var s:sequence of string:='ab'; end.","begin Writeln('ab'.Take(1.5)); end.","begin Writeln('ab'.Contains(1)); end.","procedure P(var s:sequence of char); begin end; begin var s:='ab'; P(s); end."}) compile_error(source,"E_TYPE");
    auto invalid=abc::compile("begin var s:sequence of char:='ab'; end."); for(auto& instruction:invalid.code) if(instruction.op==abc::Op::sequence_wrap) instruction.type=abc::Type::integer; error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("begin var a:sequence of integer:=Seq(1); var s:sequence of char:='ab'; end."); for(auto& instruction:invalid.code) if(instruction.op==abc::Op::sequence_wrap && instruction.type==abc::Type::string) { for(std::size_t i=0;i<invalid.types.size();++i) if(invalid.types[i].kind==abc::CompoundKind::sequence && invalid.types[i].element==abc::Type::integer) instruction.operand=64+i; } error([&]{abc::verify(invalid);},"E_BYTECODE");
    abc::ExecutionOptions options; options.allocation_limit=32;
    error([&]{(void)run("begin var s:sequence of char:=StringOfChar('a',100); Writeln(s.First); end.","",options);},"E_LIMIT");
    require(run("begin var s:sequence of char:='abc'; for var i:=1 to 3 do Write(s.First); end.","",options)=="aaa","String cursors share captured UTF-16 storage");
}

void sequence_concat_library() {
    result("begin var s:=Range(1,3).Concat(Range(4,5)); Writeln(s.ToArray,' ',s.ToArray); Writeln((0+s+6).ToList); Writeln(Concat(Arr(1,2),Arr(3,4)).Sum,' ',PABCSystem.Concat(Seq(5),Arr(6)).ToArray); end.","[1,2,3,4,5] [1,2,3,4,5]\n[0,1,2,3,4,5,6]\n10 [5,6]\n");
    result("begin var a:=new List<integer>; a.Add(2); var s:=Seq(1)+a; a.Add(3); Writeln(s.ToArray,' ',(a+Seq(4)).ToArray); Writeln(('a'+Range('b','c')+'d').ToArray); Writeln((Seq('ab')+'cd').ToArray); end.","[1,2,3] [2,3,4]\n[a,b,c,d]\n[ab,cd]\n");
    result("function S(n:integer):sequence of integer; begin Write(n); Result:=Seq(n); end; function N(value:integer):integer; begin Write(value); Result:=value; end; begin Writeln((S(1)+S(2)).ToArray); Writeln((S(3)+N(4)).ToArray); Writeln((N(5)+S(6)).ToArray); end.","12[1,2]\n34[3,4]\n56[5,6]\n");
    result("begin var a:=new List<integer>; a.Add(2); foreach var x in Seq(1).Concat(a) do begin Write(x,';'); if x=1 then a.Add(3); end; Writeln; end.","1;2;3;\n");
    result("begin var a:=new List<integer>; a.Add(1); var b:=new List<integer>; b.Add(2); foreach var x in a.Concat(b) do begin Write(x,';'); if x=2 then a.Add(9); end; Writeln; end.","1;2;\n");
    result("begin var s:=Seq(1)+Seq(2); foreach var x in s do foreach var y in s do Write(x,':',y,';'); Writeln; Writeln((SeqFill(0,1)+Seq(2)).ToArray,' ',(Seq(1)+SeqFill(0,2)).ToArray); end.","1:1;1:2;2:1;2:2;\n[2] [1]\n");
    result("begin Writeln(Seq(7.0).Concat(Range(0,1,0.0)).First); Writeln(Range(MaxInt,MaxInt,1).Concat(Seq(0)).Take(1).Single); Writeln(Seq(7.0).Concat(Range(0,1,0.0)).ElementAtOrDefault(-1)); end.","7\n2147483647\n0\n");
    result("type R=record x:integer; a:array of integer; end; begin var r:R; r.x:=1; r.a:=Arr(2); var s:=Seq(r)+r; r.x:=9; r.a[0]:=3; var a:=s.ToArray; a[0].x:=7; Writeln(a[0].x,' ',a[1].x,' ',r.x,' ',a[1].a[0]); end.","7 1 9 3\n");
    result("begin var a:=Seq(1); var s:=Seq(a)+a; Writeln(s.Count,' ',s.First=a,' ',s.Last=a); var t:=a+Seq(a); Writeln(t.Count,' ',t.First=a); Writeln((Seq(1bi)+2bi).Sum); end.","2 True True\n2 True\n3\n");
    result("function Concat(a,b:array of integer):integer; begin Result:=99; end; begin Writeln(Concat(Arr(1),Arr(2)),' ',PABCSystem.Concat(Arr(1),Arr(2)).Sum); end.","99 3\n");
    for (const auto source:{"begin var s:sequence of integer; var x:=s.Concat(Seq(1)); end.","begin var s:sequence of integer; var x:=Seq(1).Concat(s); end.","begin var x:=Seq(1)+nil; end.","begin var x:=nil+Seq(1); end.","begin var x:=Concat(nil,Seq(1)); end.","begin var a:array of integer; var x:=a+Seq(1); end."}) runtime_error(source,"E_NIL");
    runtime_error("begin Seq(1.0).Concat(Range(0,1,0.0)).Count; end.","E_RANGE");
    runtime_error("begin Range(MaxInt,MaxInt,1).Concat(Seq(0)).Count; end.","E_OVERFLOW");
    runtime_error("begin var a:=new List<integer>; a.Add(1); foreach var x in a.Concat(Seq(2)) do a.Add(3); end.","E_MODIFIED");
    for (const auto source:{"begin Seq(1).Concat(Seq(2.0)); end.","begin Seq(1).Concat; end.","begin Seq(1).Concat(Seq(2),Seq(3)); end.","begin var a:=Seq(1)+2.0; end.","begin var a:sequence of real:=Seq(1)+Seq(2); end.","begin var a:=(new integer[1,2]).Concat(Seq(1)); end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions options; options.allocation_limit=80; options.instruction_limit=1000;
    require(run("begin Writeln(SeqFill(MaxInt,1).Concat(Seq(2)).Take(3).Sum); end.","",options)=="3\n","Concat starts a huge source without materialization");
    options={}; options.call_limit=3;
    error([&]{(void)run("begin var s:=Seq(1); for var i:=1 to 4 do s:=s+1; end.","",options);},"E_LIMIT");
    error([&]{(void)run("begin var s:=Seq(1); for var i:=1 to 4 do s:=1+s; end.","",options);},"E_LIMIT");
    for (unsigned flags:{1U,99U}) { auto invalid=abc::compile("begin var s:=Seq(1)+Seq(2); end."); for(auto& instruction:invalid.code) if(instruction.op==abc::Op::sequence_concat) instruction.operand=flags; error([&]{abc::verify(invalid);},"E_BYTECODE"); }
    const auto p=abc::compile("begin var s:=Seq(1); end."); abc::Type sequence=abc::Type::invalid;
    for(std::size_t i=0;i<p.types.size();++i) if(p.types[i].kind==abc::CompoundKind::sequence) sequence=static_cast<abc::Type>(64+i);
    abc::Values values{p,1000}; const auto first=abc::sequence_repeat(values,sequence,1,std::int32_t{1}), second=abc::sequence_repeat(values,sequence,1,std::int32_t{2});
    options={}; auto combined=abc::sequence_concat(values,sequence,first,second,options); auto cursor=abc::sequence_begin(values,combined);
    options.cancelled=[]{return true;}; error([&]{(void)abc::sequence_resume(values,cursor,0,options);},"E_CANCELLED"); require(!values.sequence_depth,"Concat depth guard unwinds after cancellation");
    options={}; cursor=abc::sequence_begin(values,combined);
    require(abc::sequence_resume(values,cursor,0,options) && std::get<std::int32_t>(abc::sequence_at(values,cursor,0,options))==1,"Concat resume remains idempotent on the first source");
    require(abc::sequence_resume(values,cursor,1,options) && std::get<std::int32_t>(abc::sequence_at(values,cursor,1,options))==2,"Concat resumes the second source at its own index zero");
    require(!abc::sequence_resume(values,cursor,2,options) && !abc::sequence_resume(values,cursor,2,options),"Concat end is idempotent");
    for (int left=0;left<=6;++left) for (int right=0;right<=6;++right) {
        std::string expected="["; for(int i=0;i<left+right;++i){if(i)expected+=","; expected+=std::to_string(i<left ? i+1 : i-left+10);} expected+="]\n";
        result("begin Writeln(Range(1,"+std::to_string(left)+").Concat(Range(10,"+std::to_string(right+9)+")).ToArray); end.",expected);
    }
}

void default_arguments_language() {
    result("function F(a:integer;b:integer:=3):integer; begin Result:=a+b; end; function G(a:integer:=4;b:real:=2.5):real; begin Result:=a+b; end; begin Writeln(F(2),' ',F(2,7),' ',G,' ',G(),' ',G(1)); end.","5 9 6.5 6.5 3.5\n");
    result("var value:integer:=F; function F(a:integer:=3):integer; begin Result:=a*2; end; begin Writeln(value); end.","6\n");
    result("procedure P(a:integer:=3); begin Write(a,';'); end; begin P; P(); P(7); Writeln; end.","3;3;7;\n");
    result("var n:integer; function Next:integer; begin Inc(n); Write('N'); Result:=n; end; function F(a:integer;b:integer:=Next;c:integer:=Next):integer; begin Result:=a+b+c; end; function A:integer; begin Write('A'); Result:=10; end; begin Writeln(F(A)); Writeln(F(1,9)); Writeln(F(1,2,3)); Writeln(n); end.","ANN13\nN13\n6\n3\n");
    result("var x:integer:=5; function Value:integer; begin Result:=x; end; function F(a:integer:=Value):integer; begin Result:=a; end; function G(x:integer):integer; begin Result:=F; end; begin Writeln(G(99)); x:=7; Writeln(F); end.","5\n7\n");
    result("function F(a:integer:=G(2)):integer; begin Result:=a; end; function G(a:integer):integer; begin Result:=a*3; end; begin Writeln(F,' ',F(9)); end.","6 9\n");
    result("function F(a:array of integer:=new integer[1]):integer; begin Inc(a[0]); Result:=a[0]; end; function Text(s:string:=nil):boolean; begin Result:=s=nil; end; begin Writeln(F,' ',F,' ',Text); end.","1 1 True\n");
    result("function F(a:byte:=default(byte)):byte; begin Result:=a; end; function G(a:integer:=2;b:integer:=2):integer; begin Result:=a+b; end; begin Writeln(F,' ',F(7),' ',G,' ',G(3),' ',G(3,4)); end.","0 7 4 5 7\n");
    result("function F(a:integer:=F()):integer; begin Result:=a; end; begin Writeln(F(42)); end.","42\n");
    result("begin Writeln(default(integer),' ',default(int64),' ',default(real),' ',default(boolean),' ',Ord(default(char)),' ',default(BigInteger)); Writeln(default(string)=nil,' ',default(array of integer)=nil,' ',default(sequence of integer)=nil,' ',default(List<integer>)=nil); end.","0 0 0 False 0 0\nTrue True True True\n");
    result("type R=record s:string; a:array of integer; x:integer; end; begin var r:=default(R); Writeln(r.s=nil,' ',r.a=nil,' ',r.x); var made:=new R; Writeln(made.s='',' ',made.s=nil); end.","True True 0\nTrue False\n");
    result("type R=record s:string; end; function F(a:R:=default(R)):boolean; begin Result:=a.s=nil; end; function G(a:Text:=default(Text)):boolean; begin Result:=a=nil; end; begin Writeln(F,' ',G); end.","True True\n");
    for (const auto source:{"function F(a:integer;b:integer:=2):integer; begin Result:=a+b; end; begin F; end.","procedure P(var x:integer:=2); begin end; begin end.","procedure P(a:integer:=2;b:integer); begin end; begin end.","procedure P(a:integer:=1.5); begin end; begin end.","function F:integer; begin Result:=1; end; begin F(1); end."}) compile_error(source,"E_TYPE");
    compile_error("procedure P(a:integer:=UnknownDefault); begin end; begin end.","E_NAME");
    compile_error("procedure P(a,b:integer:=2); begin end; begin end.","E_TYPE");
    compile_error("var x:integer; procedure P(a:integer:=x); begin end; begin end.","E_TYPE");
    compile_error("var x:integer; function F(a:integer):integer; begin Result:=a; end; procedure P(a:integer:=F(x)); begin end; begin end.","E_TYPE");
    compile_error("procedure P(a:integer;b:integer:=a); begin end; begin end.","E_NAME");
    result("begin var f:Text; f:=nil; Writeln(f=nil); end.","True\n");
    result("begin var f:Text; var g:Text; Writeln(f=f,' ',f=g); end.","True False\n");
    result("begin var f:Text:=nil; var g:=default(Text); Writeln(f=g,' ',f=nil,' ',(new Text)<>f); end.","True True True\n");
    runtime_error("begin var f:Text:=nil; f.Close; end.","E_NIL");
    compile_error("function F(a:integer:=1 div 0):integer; begin Result:=a; end; begin Writeln(F(7)); end.","E_DIV_ZERO");
    runtime_error("function Zero:integer:=0;function F(a:integer:=1 div Zero):integer; begin Result:=a; end; begin Writeln(F); end.","E_DIV_ZERO");
    abc::ExecutionOptions options; options.call_limit=8;
    error([&]{(void)run("function F(a:integer:=F()):integer; begin Result:=a; end; begin F; end.","",options);},"E_LIMIT");
    auto invalid=abc::compile("begin var s:=default(string); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::make_default) instruction.operand=3;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    const auto checked=abc::compile("function Zero:integer:=0;function F(a:integer:=1 div Zero):integer; begin Result:=a; end; begin Writeln(F(7)); end.");
    std::istringstream in; std::ostringstream out; abc::execute(checked,in,out);
    require(out.str()=="7\n","Provided arguments skip default expressions completely");
}

void school_minmax_library() {
    result("uses School; begin Writeln(MinMax(Arr(4,-7,9,2)),' ',School.MinMax(Arr(int64(-9223372036854775808),MaxInt64))); var a:=new List<real>; a.Add(1.5); a.Add(-2.25); Writeln(a.MinMax); Writeln(MinMax(new integer[0]),' ',MinMax(new int64[0])); var r:=MinMax(new real[0]); Writeln(r.Item1>1e308,' ',r.Item2< -1e308); end.","(-7,9) (-9223372036854775808,9223372036854775807)\n(-2.25,1.5)\n(2147483647,-2147483648) (9223372036854775807,-9223372036854775808)\nTrue True\n");
    result("uses School; function MinMax(a:array of integer):integer; begin Result:=7; end; begin var a:=Arr(4,2,8); Writeln(MinMax(a),' ',School.MinMax(a),' ',a.MinMax()); end.","7 (2,8) (2,8)\n");
    result("uses School; begin SetRandomSeed(1); MinMax(Arr(3,1,2)); Writeln(Random(100)); end.","24\n");
    std::string literal="Arr("; std::int32_t low=INT32_MAX,high=INT32_MIN; std::uint32_t state=17;
    for (unsigned i=0;i<1000;++i) {
        state=1664525U*state+1013904223U; const auto number=static_cast<std::int32_t>(state%200001)-100000;
        if (number<low) low=number;
        if (number>high) high=number;
        if (i) literal+=",";
        literal+=std::to_string(number);
    }
    literal+=")";
    result("uses School; begin Writeln(MinMax("+literal+")); end.","("+std::to_string(low)+","+std::to_string(high)+")\n");
    runtime_error("uses School; begin var a:array of integer; MinMax(a); end.","E_NIL");
    runtime_error("uses School; begin var a:List<int64>:=nil; MinMax(a); end.","E_NIL");
    for (const auto source:{"uses School; begin MinMax(new byte[0]); end.","uses School; begin MinMax(new integer[1,2]); end.",
        "uses School; begin MinMax(Arr('ab')); end.","uses School; begin MinMax(nil); end.",
        "uses School; begin MinMax(Arr(1),Arr(2)); end.","uses School; begin var a:=Arr(1); a.MinMax(1); end.",
        "uses School; begin var t:(integer,integer):=MinMax(Arr(int64(1))); end."}) compile_error(source,"E_TYPE");
    compile_error("begin MinMax(Arr(1)); end.","E_NAME");
    auto program=abc::compile("uses School; begin MinMax(Arr(1,2)); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::school_minmax) instruction.operand=64;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("uses School; begin MinMax(Arr(1,2)); end.");
    program.types.back().fields[1].type=abc::Type::int64;
    error([&]{abc::verify(program);},"E_BYTECODE");
    abc::ExecutionOptions options; options.instruction_limit=100;
    error([&]{(void)run("uses School; begin MinMax(new integer[10000]); end.","",options);},"E_LIMIT");
    options={}; std::size_t polls=0; options.cancelled=[&]{return ++polls>20;};
    error([&]{(void)run("uses School; begin MinMax(new integer[10000]); end.","",options);},"E_CANCELLED");
    options={}; options.allocation_limit=1;
    error([&]{(void)run("uses School; begin MinMax(new integer[0]); end.","",options);},"E_LIMIT");
}

void tuple_library() {
    result("uses School; type Pair=(int64,string); function Data:Pair; begin Result:=(42,'answer'); end; begin var p:=Data; Writeln(p,' ',p[0],' ',p.Item2); Writeln(Rec(1,'ab',True)); Writeln(НОДНОК(-18,30),' ',School.НОДНОК(-9223372036854775808,0)); end.","(42,answer) 42 answer\n(1,ab,True)\n(-6,90) (-9223372036854775808,0)\n");
    result("begin var a:(integer,integer); var b:(integer,integer):=nil; Writeln(a=nil,' ',a=b,' ',a=(0,0)); a:=(1,2); b:=a; a:=(3,4); Writeln(a,' ',b,' ',b=(1,2),' ',b<>(1,3)); end.","True True False\n(3,4) (1,2) True True\n");
    result("type R=record x:integer; a:array of integer; end; begin var r:R; r.x:=1; r.a:=Arr(2); var t:=(r,True); r.x:=9; r.a[0]:=7; Writeln(t); var c:=t.Item1; c.x:=3; Writeln(t.Item1.x,' ',c.x); t.Item1.a[0]:=8; Writeln(r.a[0]); end.","((1,[7]),True)\n1 3\n8\n");
    result("begin var a:=new List<(integer,string)>; a.Add((1,'ab')); Writeln(a.Contains((1,'ab')),' ',a.Contains((2,'ab')),' ',a); var t:=((1,2),Arr(3)); var u:=((1,2),t.Item2); Writeln(t=u); end.","True False [(1,ab)]\nTrue\n");
    result("type T=(integer,integer,integer,integer,integer,integer,integer); begin var t:=new T(1,2,3,4,5,6,7); Writeln(t,' ',t[6]); var a:=new (integer,integer)[2]; Writeln(a); a[0]:=(1,2); Writeln(a); end.","(1,2,3,4,5,6,7) 7\n[nil,nil]\n[(1,2),nil]\n");
    result("function N(x:integer):integer; begin Write(x); Result:=x; end; begin var t:=(N(1),N(2),N(3)); Writeln('|',t); end.","123|(1,2,3)\n");
    result("type T=(integer,integer); procedure Change(var t:T); begin t:=(3,4); end; begin var t:=(1,2); var u:=t; Change(t); Writeln(t,' ',u); end.","(3,4) (1,2)\n");
    result("function Rec(a,b:integer):integer; begin Result:=7; end; begin Writeln(Rec(1,2),' ',PABCSystem.Rec(1,2)); end.","7 (1,2)\n");
    for (const auto source:{"begin var t:=(1,2); t.Item1:=3; end.","begin var t:=(1,2); t[0]:=3; end.",
        "begin var t:=(1,2); Inc(t.Item1); end.","type T=(integer,integer); begin var t:=new T; end.",
        "begin var t:=(1,2); var i:=0; Writeln(t[i]); end.","begin var t:=(nil,1); end.",
        "begin var t:(int64,int64); var p:=(1,2); t:=p; end.","uses School; begin НОДНОК(1.5,2); end.",
        "uses School; begin var t:(integer,integer):=НОДНОК(2,4); end."}) compile_error(source,"E_TYPE");
    compile_error("begin var t:=(1,2); Writeln(t[2]); end.","E_RANGE");
    compile_error("begin var t:=(1,2,3,4,5,6,7,8); end.","E_UNSUPPORTED");
    compile_error("begin НОДНОК(2,4); end.","E_NAME");
    runtime_error("begin var t:(integer,string); Writeln(t.Item1); end.","E_NIL");
    runtime_error("uses School; begin НОДНОК(0,0); end.","E_DIV_ZERO");
    runtime_error("uses School; begin НОДНОК(-9223372036854775808,-1); end.","E_OVERFLOW");
    auto program=abc::compile("begin var t:=(1,2); Writeln(t.Item1); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::get_field) instruction.op=abc::Op::ref_field;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin var t:=(1,2); end.");
    program.types[0].fields[0].name="wrong";
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin var t:=(1,2); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::tuple_literal) instruction.op=abc::Op::school_pair;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin var t:=(1,2); end.");
    program.code.push_back({abc::Op::make_default,static_cast<abc::Type>(64),1,{}});
    error([&]{abc::verify(program);},"E_BYTECODE");
    abc::ExecutionOptions options; options.allocation_limit=1;
    error([&]{(void)run("begin Writeln((1,2)); end.","",options);},"E_LIMIT");
}

void unicode_character_library() {
    result("begin Writeln(LowerCase('Ё'),' ',UpperCase('я'),' ',UpCase('ς'),' ',LowCase('Ä')); Writeln('Ж'.ToLower,' ','ж'.ToUpper(),' ','Я'.Code); Writeln(Code(#65535)); end.","ё Я Σ ä\nж Ж 1071\n65535\n");
    result("begin Writeln('Я'.IsLetter,' ','字'.IsLetter,' ','ª'.IsLetter,' ','Ⅳ'.IsLetter,' ',#55296.IsLetter); Writeln('١'.IsDigit,' ','９'.IsDigit,' ','²'.IsDigit,' ','0'.IsDigit); Writeln('ß'.IsLower,' ','ǅ'.IsUpper,' ','Σ'.IsUpper,' ','中'.IsLower); end.","True True True False False\nTrue True False True\nTrue False True False\n");
    result("begin var s:string:='ЯЁÄΣ𐐀'; Writeln(LowerCase(s),' ',s.ToLower()); s:='яёäς𐐨'; Writeln(UpperCase(s),' ',s.ToUpper); Writeln(Length(UpperCase('ß'+'')),' ',UpperCase('ß'+'')); end.","яёäσ𐐨 яёäσ𐐨\nЯЁÄΣ𐐀 ЯЁÄΣ𐐀\n1 ß\n");
    result("begin Writeln(Ord(LowerCase(#55296)),' ',Ord(UpperCase(#56320))); var s:=#55296'Я'#56320; var t:=s.ToLower; Writeln(Length(t),' ',Ord(t[1]),' ',t[2],' ',Ord(t[3])); Writeln(LowerCase('')='',' ',UpperCase('')=''); end.","55296 56320\n3 55296 я 56320\nTrue True\n");
    result("function UpperCase(c:char):char; begin Result:='X'; end; begin Writeln(UpperCase('я'),' ',PABCSystem.UpperCase('я'),' ','я'.ToUpper); end.","X Я Я\n");
    runtime_error("begin var s:string; s:=nil; LowerCase(s); end.","E_NIL");
    runtime_error("begin var s:string:=nil; s.ToUpper; end.","E_NIL");
    runtime_error("begin var c:='١'; c.ToDigit; end.","E_FORMAT");
    for (const auto source:{"begin IsLetter('ab'); end.","begin IsDigit(1); end.","begin var c:char:=LowerCase('ab'); end.",
        "begin var s:='ab'; s.ToUpper(1); end.","begin var c:='я'; c.IsUpper(1); end."}) compile_error(source,"E_TYPE");
    std::string expected;
    for (char c='A';c<='Z';++c) expected+=char(c+32);
    result("begin for var c:='A' to 'Z' do Write(c.ToLower); end.",expected);
    abc::ExecutionOptions options; options.instruction_limit=100;
    error([&]{(void)run("begin LowerCase(StringOfChar('A',10000)); end.","",options);},"E_LIMIT");
    options={}; std::size_t polls=0; options.cancelled=[&]{return ++polls>20;};
    std::string supplementary="x"; for (unsigned i=0;i<10000;++i) supplementary+="𐐨";
    error([&]{(void)run("begin UpperCase('"+supplementary+"'); end.","",options);},"E_CANCELLED");
}

void unicode_identifiers_and_school_aliases() {
    result("program Проверка; type Запись=record Поле:integer; end; var ДАННЫЕ:Запись; function Удвоить(Число:integer):integer; begin Result:=число*2; end; begin данные.поле:=21; Writeln(УДВОИТЬ(Данные.ПОЛЕ)); end.","42\n");
    result("begin var ЁЖ:=7; var Äpfel:=3; var ΔΕΛΤΑ:=5; var 数字2:=9; Writeln(ёж,' ',äPFEL,' ',δελτα,' ',数字2); end.","7 3 5 9\n");
    result("uses School; begin Writeln(НОД(18,30),' ',нок(18,30),' ',School.НоД(-18,30),' ',School.НоК(-18,30)); Writeln(НОД(-9223372036854775808,2),' ',НОК(0,-9223372036854775808)); end.","6 90 6 90\n2 0\n");
    result("uses School; function НОД(a,b:integer):integer; begin Result:=7; end; begin Writeln(НОД(18,30),' ',School.НОД(18,30)); end.","7 6\n");
    result("uses School; begin Writeln(School.Dec('ſ',36),' ',School.Dec('ı',36),' ',School.Dec('ſı',36)); end.","28 18 1026\n");
    std::string expected;
    for (int a= -12;a<=12;++a) for (int b= -12;b<=12;++b) {
        auto left=a,right=b;
        while (right) { const auto rem=left%right; left=right; right=rem; }
        const auto gcd=left<0 ? -left : left;
        expected+=std::to_string(gcd)+" "+std::to_string(gcd ? (a<0 ? -a : a)/gcd*(b<0 ? -b : b) : 0)+"\n";
    }
    result("uses School; begin for var a:=-12 to 12 do for var b:=-12 to 12 do if (a<>0) or (b<>0) then Writeln(НОД(a,b),' ',НОК(a,b)) else Writeln(НОД(a,b),' ',0); end.",expected);
    compile_error("begin var СЧЁТ:=1; var счёт:=2; end.","E_DUPLICATE");
    compile_error("type Р=record Ё:integer; ё:integer; end; begin end.","E_DUPLICATE");
    compile_error("begin var á:=1; end.","E_SYNTAX");
    compile_error("begin var 𐐀:=1; end.","E_SYNTAX");
    compile_error("begin var a١:=1; end.","E_SYNTAX");
    compile_error("begin НОД(2,4); end.","E_NAME");
    compile_error("uses School; begin НОК(1.5,2); end.","E_TYPE");
    compile_error("uses School; begin var n:integer:=НОД(2,4); end.","E_TYPE");
    runtime_error("uses School; begin НОК(0,0); end.","E_DIV_ZERO");
    for (const auto source:{"uses School; begin НОД(-9223372036854775808,0); end.",
        "uses School; begin НОД(-9223372036854775808,-1); end.",
        "uses School; begin НОК(-9223372036854775808,2); end.","uses School; begin НОК(MaxInt64,2); end."}) runtime_error(source,"E_OVERFLOW");
    for (const auto& source:{std::string{"begin var ноль:=0; Writeln(1 div ноль); end."},std::string{"begin Writeln('я🌍'); неизвестное; end."}}) {
        const auto offset=source.find(source.find("div")!=std::string::npos ? "div" : "неизвестное");
        try { (void)run(source); require(false,"Expected a located Unicode diagnostic"); }
        catch (const abc::Error& caught) {
            require(caught.location.offset==offset && caught.location.column==abc::from_utf8(source.substr(0,offset)).size()+1,
                "Diagnostics retain byte offsets and count UTF-16 columns after Cyrillic and supplementary text");
        }
    }
}

void school_fold_library() {
    result("uses School; begin var a:=Arr(int64(18),30,42); var g:int64:=GCD(a); Writeln(g,' ',LCM(a),' ',GCD(18,30,42)); Writeln(School.GCD(18,30),' ',School.LCM(4,6),' ',PABCSystem.GCD(18,30)); end.","6 630 6\n6 12 6\n");
    result("uses School; begin var narrow:integer:=GCD(18,30); var wide:int64:=School.GCD(18,30); Writeln(narrow,' ',wide); Writeln(GCD(-7),' ',LCM(-7),' ',School.GCD(-9223372036854775808),' ',School.LCM(-9223372036854775808)); end.","6 6\n-7 -7 -9223372036854775808 -9223372036854775808\n");
    result("uses School; begin Writeln(School.LCM(-4,6),' ',School.LCM(4,-6),' ',School.LCM(-4,-6),' ',LCM(2,3,4)); Writeln(School.GCD(-4,-6),' ',GCD(0,0),' ',LCM(0,0),' ',LCM(int64(0),-9223372036854775808)); end.","-12 12 -12 12\n2 0 0 0\n");
    result("uses School; function GCD(n:integer):integer; begin Result:=7; end; begin Writeln(GCD(12),' ',School.GCD(12),' ',PABCSystem.GCD(12,18)); end.","7 12 6\n");
    result("uses School; function N(x:integer):int64; begin Write(x); Result:=x; end; begin Writeln('|',GCD(N(2),N(4),N(6))); end.","246|2\n");
    result("uses School; begin SetRandomSeed(1); GCD(2,4,6); LCM(2,3,4); Writeln(Random(100)); end.","24\n");
    for (const auto source:{"uses School; begin GCD(); end.","uses School; begin LCM(); end.",
        "uses School; begin School.GCD(nil); end.","uses School; begin var a:array of int64; LCM(a); end.",
        "uses School; begin GCD(new int64[0]); end."}) runtime_error(source,"E_RANGE");
    runtime_error("uses School; begin School.LCM(0,0); end.","E_DIV_ZERO");
    for (const auto source:{"uses School; begin School.LCM(MaxInt64,MaxInt64); end.",
        "uses School; begin School.LCM(0,-9223372036854775808); end.",
        "uses School; begin School.GCD(-9223372036854775808,0); end."}) runtime_error(source,"E_OVERFLOW");
    result("uses School; begin Writeln(LCM(MaxInt64,MaxInt64)); end.","9223372036854775807\n");
    for (const auto source:{"uses School; begin GCD(Arr(2,4)); end.","uses School; begin LCM(new List<int64>); end.",
        "uses School; begin GCD(1.5); end.",
        "uses School; begin var n:integer:=School.GCD(2,4); end.","begin GCD(2,4,6); end."}) compile_error(source,"E_TYPE");
    auto program=abc::compile("uses School; begin GCD(2,4,6); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::school_fold) instruction.operand=2;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("uses School; begin GCD(2,4,6); end.");
    program.types[0].element=abc::Type::integer;
    error([&]{abc::verify(program);},"E_BYTECODE");
    abc::ExecutionOptions options; options.instruction_limit=100;
    error([&]{(void)run("uses School; begin GCD(new int64[10000]); end.","",options);},"E_LIMIT");
    options={}; std::size_t polls=0; options.cancelled=[&]{return ++polls>20;};
    error([&]{(void)run("uses School; begin GCD(new int64[10000]); end.","",options);},"E_CANCELLED");
    std::string many="School.GCD(1";
    for (unsigned i=1;i<4096;++i) many+=",1";
    result("uses School; begin Writeln("+many+")); end.","1\n");
    compile_error("uses School; begin "+many+",1); end.","E_SYNTAX");
}

void school_text_library() {
    std::vector<std::string> texts{""}; std::size_t start=0;
    for (unsigned length=1;length<=4;++length) {
        const auto end=texts.size();
        for (auto i=start;i<end;++i) for (char c:std::string_view{"abc"}) texts.push_back(texts[i]+c);
        start=end;
    }
    const std::vector<std::string> mappings(texts.begin(),texts.begin()+13);
    const auto array=[](const std::vector<std::string>& words) {
        std::string result="Arr(";
        for (std::size_t i=0;i<words.size();++i) { if (i) result+=","; result+="'"+words[i]+"'"; }
        return result+")";
    };
    std::string expected;
    for (const auto& text:texts) for (const auto& source:mappings) for (const auto& target:mappings) {
        auto sequential=text,last=text; std::string translated;
        for (std::size_t i=0;i<source.size();++i) {
            std::string next;
            for (char c:sequential) if (c!=source[i]) next+=c; else if (i<target.size()) next+=target[i];
            sequential=std::move(next);
        }
        for (char c:text) { const auto i=source.find(c); if (i==std::string::npos) translated+=c; else if (i<target.size()) translated+=target[i]; }
        if (!source.empty()) { const auto i=last.rfind(source); if (i!=std::string::npos) last.replace(i,source.size(),target); }
        expected+=sequential+"|"+translated+"|"+last+"\n";
    }
    result("uses School; begin var texts:="+array(texts)+"; var sources:="+array(mappings)+"; var targets:="+array(mappings)+"; foreach var text in texts do foreach var source in sources do foreach var target in targets do begin var last:=text; ReplaceLast(last,source,target); Writeln(ReplaceMany(text,source,target),'|',Translate(text,source,target),'|',last); end; end.",expected);
    result("uses School; begin Writeln(ReplaceMany('абба','аб','ба'),' ',Translate('абба','аб','ба')); var s:='ааа'; School.ReplaceLast(s,'аа','X'); Writeln(s); Writeln('aaa'.ReplaceMany(Arr('aa'),Arr('X'+''))); end.","аааа бааб\nаX\nXa\n");
    result("uses School; begin var a:=new List<string>; a.Add('ab'); a.Add('X'); Writeln(ReplaceMany('abab',a,Arr('X'+'','Y'))); Writeln('abcabc'.ReplaceMany(Arr('ab','c'),Arr('X'+''))); Writeln(ReplaceMany('aa',Arr('a'+''),Arr('ba'))); end.","YY\nXX\nbaba\n");
    result("uses School; begin var sources:=new List<string>; sources.Add('ab'); var targets:=new List<string>; targets.Add(nil); Writeln(ReplaceMany('ababC',sources,targets)); Writeln(ReplaceMany('abc',new string[0],targets)); end.","C\nabc\n");
    result("uses School; begin var s:string:=ReplaceMany(nil,'',''); Writeln(s=nil,' ',Length(s)); Writeln(Translate('',nil,nil)='',' ',Translate('abc','x',nil)); Writeln(Translate('ab','aa','Z'),' ',Translate('ab','ab','X')); end.","False 0\nTrue abc\nZb X\n");
    result("uses School; begin var s:string:=nil; ReplaceLast(s,nil,nil); Writeln(s=nil); s:='abc'; ReplaceLast(s,'x','y'); Writeln(s); ReplaceLast(s,s,'X'); Writeln(s); end.","True\nabc\nX\n");
    result("uses School; var a:array of string; function Index:integer; begin Write('I'); Result:=0; end; function Source:string; begin Write('S'); a[0]:='bbb'; Result:='bb'; end; function Target:string; begin Write('T'); Result:='X'; end; begin a:=Arr('aaa'); ReplaceLast(a[Index],Source,Target); Writeln('|',a[0]); end.","IST|bX\n");
    result("uses School; begin var a:=new List<string>; a.Add('abc'); foreach var s in a do ReplaceLast(a[0],'zz','X'); Writeln(a); end.","[abc]\n");
    result("uses School; begin Writeln(School.ToInts64('2147483648 -9223372036854775808 9223372036854775807')); Writeln(' 1'#9'2'#10'3'#13'4 '.ToInts64); Writeln(ToInts64(''),' ',ToInts64('  '),' ',ToInts64(#11'42'#11)); end.","[2147483648,-9223372036854775808,9223372036854775807]\n[1,2,3,4]\n[] [] [42]\n");
    result("uses School; function B:boolean; begin Write('B'); Result:=False; end; begin Writeln(Imp(False,False),' ',False.Imp(True),' ',True.Imp(False),' ',School.Imp(True,True)); Writeln(False.Imp(B)); end.","True True False True\nBTrue\n");
    result("uses School; function Translate(s,a,b:string):string; begin Result:='own'; end; begin Writeln(Translate('ab','ab','bc'),' ',School.Translate('ab','ab','bc'),' ','ab'.Translate('ab','bc')); end.","own bc bc\n");
    for (const auto source:{"uses School; begin ReplaceMany('',nil,''); end.","uses School; begin ReplaceMany('','',nil); end.",
        "uses School; begin Translate(nil,'',''); end.","uses School; begin Translate('a',nil,''); end.","uses School; begin Translate('a','a',nil); end.",
        "uses School; begin var s:string:=nil; ReplaceLast(s,'a','b'); end.","uses School; begin ToInts64(nil); end.",
        "uses School; begin var a:array of string:=nil; ReplaceMany('',new string[0],a); end.",
        "uses School; begin var a:=new List<string>; a.Add(nil); ReplaceMany('',a,Arr('X'+'')); end.",
        "uses School; begin ReplaceMany('',Arr('a'+''),nil); end."}) runtime_error(source,"E_NIL");
    runtime_error("uses School; begin ReplaceMany('',Arr(''),Arr('X'+'')); end.","E_RANGE");
    runtime_error("uses School; begin ToInts64('9223372036854775808'); end.","E_OVERFLOW");
    runtime_error("uses School; begin ToInts64('1'#160'2'); end.","E_FORMAT");
    runtime_error("uses School; begin var a:=new List<string>; a.Add('abc'); foreach var s in a do ReplaceLast(a[0],'a','a'); end.","E_MODIFIED");
    runtime_error("uses School; begin ReplaceMany('aa',Arr('a'+''),Arr(StringOfChar('X',1048576))); end.","E_LIMIT");
    runtime_error("uses School; begin var s:='ab'; ReplaceLast(s,'a',StringOfChar('X',1048576)); end.","E_LIMIT");
    for (const auto source:{"begin ReplaceMany('a','b','c'); end.","begin Translate('a','b','c'); end.","begin var s:='a'; ReplaceLast(s,'a','b'); end.","begin ToInts64('1'); end.","begin Imp(True,False); end."}) compile_error(source,"E_NAME");
    for (const auto source:{"uses School; begin ReplaceLast('abc','a','b'); end.","uses School; begin foreach var s in Arr('aa') do ReplaceLast(s,'a','b'); end.",
        "uses School; begin ReplaceMany('a',Arr(1),Arr('b')); end.","uses School; begin ReplaceMany('a',Arr('a'),'b'); end.",
        "uses School; begin ToInts64('1',2); end.","uses School; begin var a:array of integer:=ToInts64('1'); end.","uses School; begin Imp(1,2); end."}) compile_error(source,"E_TYPE");
    auto program=abc::compile("uses School; begin var s:='abc'; ReplaceLast(s,'a','b'); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::replace_last) instruction.operand=1;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("uses School; begin ReplaceMany('abc',Arr('a'+''),Arr('b'+'')); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::replace_many) instruction.operand=static_cast<std::size_t>(abc::Type::string);
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("uses School; begin ToInts64('1'); end.");
    program.types[0].element=abc::Type::integer;
    error([&]{abc::verify(program);},"E_BYTECODE");
    abc::ExecutionOptions options; options.allocation_limit=5;
    error([&]{(void)run("uses School; begin ToInts64('1 2 3 4 5 6'); end.","",options);},"E_LIMIT");
    options={}; options.instruction_limit=50'000;
    require(run("uses School; begin Writeln(Length(ReplaceMany(StringOfChar('a',10000)+'b',Arr(StringOfChar('a',5000)+'c'),Arr('X'+'')))); end.","",options)=="10001\n","Substring replacement scans repetitive text within linear work budget");
    options={}; std::size_t polls=0; options.cancelled=[&]{return ++polls>20;};
    error([&]{(void)run("uses School; begin Translate(StringOfChar('a',10000),'a','b'); end.","",options);},"E_CANCELLED");
    std::string wide_array="Arr(0";
    for (unsigned i=1;i<4096;++i) wide_array+=",0";
    result("begin Writeln(Length("+wide_array+"))); end.","4096\n");
    result("begin var flag:=True; while flag do begin Writeln(Length("+wide_array+"))); flag:=False; end; end.","4096\n");
    compile_error("begin "+wide_array+",0); end.","E_SYNTAX");
    abc::Program invalid_merge;
    invalid_merge.constants={true,std::int32_t{0},0.0};
    invalid_merge.code={{abc::Op::push,abc::Type::boolean,0,{}},{abc::Op::jump_false,abc::Type::boolean,4,{}},
        {abc::Op::push,abc::Type::integer,1,{}},{abc::Op::jump,abc::Type::invalid,5,{}},{abc::Op::push,abc::Type::real,2,{}},
        {abc::Op::drop,abc::Type::integer,0,{}},{abc::Op::halt,abc::Type::invalid,0,{}}};
    error([&]{abc::verify(invalid_merge);},"E_BYTECODE");
}

void school_factor_library() {
    const auto list=[](const std::vector<std::int64_t>& numbers) {
        std::string text="[";
        for (std::size_t i=0;i<numbers.size();++i) { if (i) text+=","; text+=std::to_string(numbers[i]); }
        return text+"]";
    };
    std::string expected;
    for (std::int64_t n= -2;n<=1000;++n) {
        std::vector<std::int64_t> factors,unique,divisors;
        auto remaining=n;
        for (std::int64_t d=2;remaining>=2 && d<=remaining/d;++d) while (remaining%d==0) { factors.push_back(d); remaining/=d; }
        if (remaining>=2) factors.push_back(remaining);
        for (const auto d:factors) if (unique.empty() || unique.back()!=d) unique.push_back(d);
        if (n<2) divisors.push_back(1);
        else for (std::int64_t d=1;d<=n;++d) if (n%d==0) divisors.push_back(d);
        expected+=list(factors)+"|"+list(unique)+"|"+std::to_string(factors.size())+"|"+std::to_string(unique.size())+"|"+list(divisors)+"|"+std::to_string(divisors.size())+"\n";
    }
    for (const auto wide:{false,true}) {
        const std::string argument=wide ? "int64(n)" : "n";
        result("uses School; begin for var n:=-2 to 1000 do Writeln(PrimeFactors("+argument+"),'|',PrimeDivisors("+argument+"),'|',PrimeFactorsCount("+argument+"),'|',PrimeDivisorsCount("+argument+"),'|',Divisors("+argument+"),'|',DivisorsCount("+argument+")); end.",expected);
    }
    result("uses School; begin Writeln(Factorize(360),' ',School.PrimeFactors(360),' ',(360).PrimeDivisors); Writeln((360).PrimeFactorsCount,' ',(360).PrimeDivisorsCount,' ',(360).DivisorsCount); Writeln(Divizors(12),' ',(12).Divizors,' ',int64(12).Divisors); end.","[2,2,2,3,3,5] [2,2,2,3,3,5] [2,3,5]\n6 3 24\n[1,2,3,4,6,12] [1,2,3,4,6,12] [1,2,3,4,6,12]\n");
    result("uses School; begin var a:List<int64>:=Factorize(longword(4294967295)); var b:List<integer>:=byte(12).Factorize; Writeln(a,' ',b); Writeln(int64(600851475143).Factorize); Writeln(PrimeFactors(MaxInt64),' ',PrimeFactorsCount(MaxInt64),' ',PrimeDivisorsCount(MaxInt64),' ',DivisorsCount(MaxInt64)); end.","[3,5,17,257,65537] [2,2,3]\n[71,839,1471,6857]\n[7,7,73,127,337,92737,649657] 7 6 96\n");
    result("uses School; begin Writeln(Factorize(4611686014132420609)); Writeln(Factorize(9223372036854775783)); Writeln(Divisors(9223372036854775783)); end.","[2147483647,2147483647]\n[9223372036854775783]\n[1,9223372036854775783]\n");
    result("uses School; begin Writeln(Factorize(1000000016000000063)); Writeln(DivisorsCount(1000000016000000063)); end.","[1000000007,1000000009]\n4\n");
    {
        const auto prime=[](std::int64_t n) { for (std::int64_t d=2;d<=n/d;++d) if (n%d==0) return false; return n>=2; };
        constexpr std::int64_t p=3037000493,q=3037000453;
        require(prime(p) && prime(q),"Independent trial division proves both near-limit factors prime");
        result("uses School; begin Writeln(Factorize("+std::to_string(p*q)+")); end.","[3037000453,3037000493]\n");
    }
    result("uses School; begin Writeln(Factorize(-2147483648),' ',Factorize(int64(-2147483648))); Writeln(Divisors(-2147483648),' ',Divisors(int64(-2147483648))); end.","[] []\n[1] [1]\n");
    result("uses School; begin var a:=FirstPrimes(4794); a[0]:=17; Writeln(Factorize(4),' ',Factorize(int64(4)),' ',Divisors(4)); a.Clear; Writeln(Divisors(12),' ',DivisorsCount(12)); end.","[4] [4] [1,4]\n[1,12] 2\n");
    result("uses School; function Factorize(n:integer):integer; begin Result:=7; end; begin Writeln(Factorize(12),' ',School.Factorize(12),' ',(12).Factorize); end.","7 [2,2,3] [2,2,3]\n");
    for (const auto source:{"uses School; begin Factorize(-2147483649); end.","uses School; begin PrimeDivisorsCount(-9223372036854775808); end.","uses School; begin Divisors(-2147483649); end."}) runtime_error(source,"E_OVERFLOW");
    runtime_error("uses School; begin var a:=FirstPrimes(4794); a.Clear; Factorize(2); end.","E_BOUNDS");
    runtime_error("uses School; begin var a:=FirstPrimes(4794); a[0]:=0; Factorize(4); end.","E_DIV_ZERO");
    runtime_error("uses School; begin var a:=FirstPrimes(4794); a[0]:=1; PrimeFactorsCount(4); end.","E_LIMIT");
    runtime_error("uses School; begin var a:=Factorize(12); foreach var n in a do a[0]:=9; end.","E_MODIFIED");
    runtime_error("uses School; begin Factorize(4611686022722355201); end.","E_FACTOR");
    runtime_error("uses School; begin PrimeFactorsCount(4611686022722355201); end.","E_FACTOR");
    for (const auto source:{"begin Factorize(12); end.","begin PrimeFactors(12); end.","begin Divisors(12); end."}) compile_error(source,"E_NAME");
    for (const auto source:{"uses School; begin Factorize(1.5); end.","uses School; begin Divisors(1,2); end.",
        "uses School; begin var n:uint64:=12; Factorize(n); end.","uses School; begin Divizors(int64(12)); end.",
        "uses School; begin var a:List<integer>:=Factorize(int64(12)); end.","uses School; begin var a:List<int64>:=Factorize(12); end."}) compile_error(source,"E_TYPE");
    auto program=abc::compile("uses School; begin var a:=Factorize(int64(12)); end.");
    program.types[0].element=abc::Type::integer;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("uses School; begin FirstPrimes(1); end.");
    program.types.push_back(program.types[0]);
    program.code.push_back({abc::Op::school_list,static_cast<abc::Type>(65),static_cast<std::size_t>(abc::SchoolList::first_primes),{}});
    error([&]{abc::verify(program);},"E_BYTECODE");
    abc::ExecutionOptions options; options.allocation_limit=30;
    error([&]{(void)run("uses School; begin Factorize(4611686018427387904); end.","",options);},"E_LIMIT");
    error([&]{(void)run("uses School; begin DivisorsCount(4611686018427387904); end.","",options);},"E_LIMIT");
    require(run("uses School; begin Writeln(PrimeFactorsCount(4611686018427387904)); end.","",options)=="62\n","Wide factor count does not allocate a result list");
    options={}; std::size_t polls=0; options.cancelled=[&]{return ++polls>30;};
    error([&]{(void)run("uses School; begin Factorize(1000000016000000063); end.","",options);},"E_CANCELLED");
    options={}; options.instruction_limit=10;
    error([&]{(void)run("uses School; begin Factorize(4611686018427387904); end.","",options);},"E_LIMIT");
}

void school_library() {
    result("uses School; begin Writeln(Digits(0),' ',Digits(-7),' ',Digits(-9223372036854775808)); Writeln(Digits(255,16),' ',School.Digits(7,2),' ',(35).Digits(36)); Writeln(Digits(123,1),' ',Digits(123,MaxInt)); end.","[0] [] []\n[15,15] [1,1,1] [35]\n[] [123]\n");
    result("uses School; begin var d:List<integer>:=Digits(12345); d[0]:=9; Writeln(d,' ',d.DigitsToInt64); var e:=new List<integer>; Writeln(e.DigitsToInt64(-2147483648)); e.Add(-1); e.Add(2); Writeln(DigitsToInt64(e)); end.","[9,2,3,4,5] 92345\n0\n-8\n");
    result("uses School; begin var d:=new List<integer>; d.Add(-2); d.Add(-1); Writeln(d.DigitsToInt64(0),' ',d.DigitsToInt64(1)); d[0]:=-3; d[1]:=-4; Writeln(d.DigitsToInt64(-2)); Writeln(DigitsToInt64(Digits(123456789012345678))); end.","-1 -3\n2\n123456789012345678\n");
    result("uses School; var d:List<integer>; function Base:integer; begin d[0]:=3; Result:=10; end; begin d:=Digits(12); Writeln(DigitsToInt64(d,Base)); end.","32\n");
    result("uses School; function Digits(n:integer):integer; begin Result:=7; end; begin Writeln(Digits(12),' ',School.Digits(12),' ',(12).Digits); end.","7 [1,2] [1,2]\n");
    result("uses School; begin Writeln(Primes(-10),' ',Primes(0),' ',Primes(1),' ',Primes(2)); Writeln(Primes(20),' ',Primes(20,2)); Writeln(Primes(-100,1),' ',Primes(-100,3)); Writeln(Primes(2147483600,MaxInt)); end.","[] [] [] [2]\n[2,3,5,7,11,13,17,19] [2,3,5,7,11,13,17,19]\n[] [2,3]\n[2147483629,2147483647]\n");
    result("uses School; begin Writeln(FirstPrimes(-1),' ',FirstPrimes(0),' ',School.FirstPrimes(5)); var a:=FirstPrimes(4794); Writeln(a.Count,' ',a[4793]); a[0]:=17; Writeln(FirstPrimes(3)); var b:=FirstPrimes(4794); Writeln(a=b,' ',a.Count,' ',b.Count,' ',b[4794]); b.Clear; Writeln(FirstPrimes(0)); end.","[] [] [2,3,5,7,11]\n4794 46351\n[17,3,5]\nTrue 4795 4795 46351\n[]\n");
    result("uses School; begin var a:=FirstPrimes(3); a[0]:=99; Writeln(FirstPrimes(3)); var b:=FirstPrimes(10000); Writeln(b.Count,' ',b[b.Count-1]); end.","[2,3,5]\n10000 104729\n");
    result("uses School; begin var a:=FirstPrimes(4794); a[0]:=17; Writeln(IsPrime(4),' ',IsPrime(int64(9))); a.Clear; Writeln(IsPrime(4)); end.","True True\nTrue\n");
    runtime_error("uses School; begin var a:=FirstPrimes(4794); a[0]:=0; IsPrime(4); end.","E_DIV_ZERO");
    runtime_error("uses School; begin var a:=Digits(123); foreach var n in a do a[0]:=9; end.","E_MODIFIED");
    runtime_error("uses School; begin var d:List<integer>:=nil; DigitsToInt64(d,1); end.","E_NIL");
    runtime_error("uses School; begin var d:=Digits(255,16); DigitsToInt64(d); end.","E_RANGE");
    runtime_error("uses School; begin DigitsToInt64(Digits(MaxInt64)); end.","E_OVERFLOW");
    runtime_error("uses School; begin FirstPrimes(-2); end.","E_BOUNDS");
    runtime_error("uses School; begin Primes(MaxInt); end.","E_LIMIT");
    runtime_error("uses School; begin var a:=FirstPrimes(4794); a.Clear; Primes(10,20); end.","E_BOUNDS");
    runtime_error("uses School; begin var a:=FirstPrimes(4794); foreach var n in a do FirstPrimes(4794); end.","E_MODIFIED");
    for (const auto source:{"begin Digits(12); end.","begin Primes(20); end.","begin FirstPrimes(3); end."}) compile_error(source,"E_NAME");
    for (const auto source:{"uses School; begin Digits(1.5); end.","uses School; begin DigitsToInt64(Arr(1,2)); end.",
        "uses School; begin var d:=new List<int64>; DigitsToInt64(d); end.","uses School; begin Primes(20.0); end.",
        "uses School; begin FirstPrimes(1,2); end."}) compile_error(source,"E_TYPE");
    {
        auto program=abc::compile("uses School; begin var d:=Digits(12); end.");
        for (auto& instruction:program.code) if (instruction.op==abc::Op::school_list) instruction.operand=99;
        error([&]{abc::verify(program);},"E_BYTECODE");
        program=abc::compile("uses School; begin var d:=Digits(12); end.");
        for (auto& instruction:program.code) if (instruction.op==abc::Op::school_list) instruction.operand=static_cast<std::size_t>(abc::SchoolList::primes);
        error([&]{abc::verify(program);},"E_BYTECODE");
        program=abc::compile("uses School; begin var d:=Digits(12); end.");
        program.types[0].element=abc::Type::real;
        error([&]{abc::verify(program);},"E_BYTECODE");
        abc::ExecutionOptions options; options.allocation_limit=20;
        error([&]{(void)run("uses School; begin Primes(100); end.","",options);},"E_LIMIT");
        options.allocation_limit=1'048'576; std::size_t polls=0; options.cancelled=[&]{return ++polls>1000;};
        error([&]{(void)run("uses School; begin FirstPrimes(10000); end.","",options);},"E_CANCELLED");
        options.cancelled={}; options.instruction_limit=1'000'000;
        error([&]{(void)run("uses School; begin var a:=FirstPrimes(4794); a[0]:=1; FirstPrimes(4794); end.","",options);},"E_LIMIT");
    }
    const auto reference=[](std::uint64_t n) {
        if (n<2) return false;
        if (!(n&1U)) return n==2;
        for (std::uint64_t d=3;d<=n/d;d+=2) if (n%d==0) return false;
        return true;
    };
    for (const auto& [first,last]:{std::pair<std::int32_t,std::int32_t>{-5,50},{46300,46600},{92600,92800},{INT32_MAX-300,INT32_MAX}}) {
        std::string expected;
        for (std::int64_t n=std::max(first,2);n<=last;++n) if (reference(static_cast<std::uint64_t>(n))) expected+=std::to_string(n)+",";
        result("uses School; begin foreach var n in Primes("+std::to_string(first)+","+std::to_string(last)+") do Write(n,','); end.",expected);
    }
    {
        const auto program=abc::compile("uses School; begin var a:=FirstPrimes(4794); Writeln(a.Count); a.Clear; end.");
        for (int execution=0;execution<2;++execution) {
            std::istringstream input; std::ostringstream output; abc::execute(program,input,output);
            require(output.str()=="4794\n","School cache is owned by an execution");
        }
    }
    for (const auto& [first,last]:{std::pair<std::uint64_t,std::uint64_t>{0,5000},{2147483648ULL,2147484648ULL}}) {
        std::vector<bool> sieve;
        if (first==0) {
            sieve.resize(static_cast<std::size_t>(last)+1,true); sieve[0]=sieve[1]=false;
            for (std::uint64_t d=2;d<=last/d;++d) if (sieve[static_cast<std::size_t>(d)])
                for (auto multiple=d*d;multiple<=last;multiple+=d) sieve[static_cast<std::size_t>(multiple)]=false;
        }
        std::string expected;
        for (auto n=first;n<=last;++n) if (first==0 ? sieve[static_cast<std::size_t>(n)] : reference(n)) expected+=std::to_string(n)+',';
        result("uses School; begin for var n:int64:="+std::to_string(first)+" to "+std::to_string(last)+" do if IsPrime(n) then Write(n,','); end.",expected);
    }
    {
        std::uint64_t p=3037000499ULL; while (!reference(p)) --p;
        auto q=p-2; while (!reference(q)) --q;
        // The high prime is independently listed at t5k.org/curios/page.php?number_id=10747.
        result("uses School; begin Writeln(IsPrime(9223372036854775783),' ',IsPrime("+std::to_string(p*q)+")); end.","True False\n");
    }
    result("uses School; begin Writeln(IsPrime(-7),' ',IsPrime(0),' ',IsPrime(1),' ',IsPrime(2),' ',IsPrime(7),' ',IsPrime(9)); var b:byte:=7; Writeln(b.IsPrime,' ',(81).IsPrime); end.","False False False True True False\nTrue False\n");
    result("uses School; begin Writeln(IsPrime(2147483647),' ',School.IsPrime(4294967297),' ',IsPrime(2305843009213693951),' ',IsPrime(MaxInt64),' ',IsPrime(3825123056546413051)); Writeln(IsPrime(4611686014132420609)); end.","True False True False False\nFalse\n");
    result("uses School; begin SetRandomSeed(1); IsPrime(2305843009213693951); Writeln(Random(100)); end.","24\n");
    result("uses School; function IsPrime(n:integer):boolean; begin Result:=false; end; begin Writeln(IsPrime(7),' ',School.IsPrime(7),' ',(7).IsPrime); end.","False True True\n");
    runtime_error("uses School; begin var n:int64:=-2147483649; IsPrime(n); end.","E_OVERFLOW");
    compile_error("begin Writeln(IsPrime(7)); end.","E_NAME");
    compile_error("uses School; begin IsPrime(7.0); end.","E_TYPE");
    compile_error("uses School; begin var n:uint64:=7; IsPrime(n); end.","E_TYPE");
    {
        abc::ExecutionOptions options; std::size_t polls=0; options.cancelled=[&]{return ++polls>15;};
        error([&]{(void)run("uses School; begin IsPrime(2305843009213693951); end.","",options);},"E_CANCELLED");
    }
    result("uses School; begin Writeln(Bin(0),' ',Bin(-10),' ',Oct(511),' ',Hex(255)); Writeln(School.Dec('ff',16),' ',School.Dec('',2),' ',Dec('1010',2)); Writeln(ToBase(-8,2),' ',ToBase(0,36),' ',ToBase(35,36),' ',ToBase(MaxInt64,16)); end.","0 1010 777 FF\n255 0 10\n0 0 Z 7FFFFFFFFFFFFFFF\n");
    result("uses School; begin Writeln((255).ToBase(16),' ',(81).PerfectSquare); School.Dec('ff',16); Dec('ff',16); Dec('F',16); var n:=7; Dec(n); Writeln(n); end.","FF 9\n6\n");
    result("uses School; begin Writeln(BinFormat(0),'|',BinFormat(1,2),'|',BinFormat(-5,-1)); Writeln(BinFormat(256,0,':')); Writeln(BinFormat(1,2,nil)); end.","00000000|00000000 00000001|00000101\n00000001:00000000\n0000000000000001\n");
    result("uses School; begin Writeln(BinFormat(-9223372036854775808,0,'')); Writeln(BinFormat(MaxInt64,0,'')); PrintDelimDefault:='|'; Writeln(BinFormat(256)); end.","1000000000000000000000000000000000000000000000000000000000000000\n0111111111111111111111111111111111111111111111111111111111111111\n00000001 00000000\n");
    result("uses School; begin Writeln(PerfectSquare(-4),' ',PerfectSquare(0),' ',PerfectSquare(1),' ',PerfectSquare(81),' ',PerfectSquare(82),' ',PerfectSquare(MaxInt64)); Writeln(PerfectSquare(9223372030926249001)); end.","-1 0 1 9 -1 -1\n3037000499\n");
    result("uses School; begin Writeln(Abs(SinDegrees(30)-0.5)<1e-12,' ',Abs(CosDegrees(60)-0.5)<1e-12,' ',Abs(TanDegrees(45)-1)<1e-12); Writeln(School.SinDegrees(0),' ',School.CosDegrees(0)); end.","True True True\n0 1\n");
    result("uses School; function Bin(n:integer):string; begin Result:='own'; end; begin Writeln(Bin(7),' ',School.Bin(7)); end.","own 111\n");
    runtime_error("uses School; begin School.Dec(nil,1); end.","E_RANGE");
    runtime_error("uses School; begin School.Dec(nil,16); end.","E_NIL");
    runtime_error("uses School; begin School.Dec('2',2); end.","E_FORMAT");
    runtime_error("uses School; begin School.Dec(' 1',10); end.","E_FORMAT");
    runtime_error("uses School; begin School.Dec('9223372036854775808Z',10); end.","E_FORMAT");
    runtime_error("uses School; begin School.Dec('9223372036854775808',10); end.","E_OVERFLOW");
    runtime_error("uses School; begin ToBase(-7,1); end.","E_RANGE");
    runtime_error("uses School; begin Bin(-9223372036854775808); end.","E_OVERFLOW");
    runtime_error("uses School; begin BinFormat(1,2147483647); end.","E_LIMIT");
    runtime_error("uses School; begin BinFormat(1,2,StringOfChar('x',1048576)); end.","E_LIMIT");
    runtime_error("uses School; begin SinDegrees(1e308); end.","E_OVERFLOW");
    compile_error("begin Writeln(Bin(7)); end.","E_NAME");
    compile_error("begin Writeln((81).PerfectSquare); end.","E_TYPE");
    compile_error("uses School; begin Bin(1.5); end.","E_TYPE");
    result("uses School; begin var u:uint64:=1; Writeln(ToBase(u,2)); end.","1\n");
    compile_error("uses School; begin BinFormat(1,' '); end.","E_TYPE");
    abc::ExecutionOptions options; std::size_t polls=0; options.cancelled=[&]{return ++polls>30;};
    error([&]{(void)run("uses School; begin School.Dec(StringOfChar('0',10000)+'1',2); end.","",options);},"E_CANCELLED");
    polls=0;
    error([&]{(void)run("uses School; begin BinFormat(1,10000,''); end.","",options);},"E_CANCELLED");
}

void collection_sequence_views() {
    result("begin var a:=Arr(1,2); var s:sequence of integer:=a; Writeln(s=a,' ',a=s); var n:array of integer; s:=n; Writeln(s=n); foreach var row:sequence of integer in Arr(Arr(7),Arr(8)) do Writeln(row.ToArray); end.","True True\nTrue\n[7]\n[8]\n");
    result("begin var a:=Arr(1,2); var s:sequence of integer:=a; a[0]:=9; a:=Arr(3); foreach var x in s do Write(x,' '); Writeln('|',Count(s),' ',PABCSystem.ToArray(s)); end.","9 2 |2 [9,2]\n");
    result("begin var a:=Arr(1,2); var s:sequence of integer:=a; foreach var x in s do begin Writeln(x); a[1]:=9; end; var b:=s.ToArray; a[0]:=7; Writeln(b); end.","1\n9\n[1,9]\n");
    result("begin var a:=new List<integer>; a.Add(1); var s:sequence of integer:=a; a.Add(2); Writeln(s.Count,' ',ToArray(a)); foreach var x in s do Write(x); Writeln; end.","2 [1,2]\n12\n");
    result("begin var a:=Arr(1,2); var s:sequence of integer:=a; var t:sequence of integer:=a; Writeln(s=t); t:=Arr(1,2); Writeln(s=t); var n:array of integer; s:=n; var l:List<integer>; t:=l; Writeln(s=nil,' ',t=nil); end.","True\nFalse\nTrue True\n");
    result("type R=record x:integer; end; function Change(r:R):integer; begin r.x:=99; Result:=r.x; end; begin var a:=new R[1]; a[0].x:=7; var s:sequence of R:=a; var b:=s.ToArray; b[0].x:=9; foreach var r in s do Writeln(Change(r)); Writeln(a[0].x,' ',b[0].x); end.","99\n7 9\n");
    result("uses School; begin var s:sequence of BigInteger:=Arr(-2bi,18446744073709551616bi,7bi); Writeln(s.MinMax,' ',MinMax(s)); var l:=new List<integer>; l.Add(7); l.Add(-3); var q:sequence of integer:=l; Writeln(q.MinMax); var e:sequence of BigInteger:=new BigInteger[0]; Writeln(e.MinMax); end.","(-2,18446744073709551616) (-2,18446744073709551616)\n(-3,7)\n(0,0)\n");
    result("function Count(a:array of integer):integer; begin Result:=7; end; begin Writeln(Count(Arr(1,2)),' ',PABCSystem.Count(Arr(1,2))); end.","7 2\n");
    for (const auto source:{"begin var l:=new List<integer>; l.Add(1); l.Add(2); var s:sequence of integer:=l; foreach var x in s do l[0]:=9; end.","begin var l:=new List<integer>; l.Add(1); var s:sequence of integer:=l; foreach var x in s do l.Clear; end."}) runtime_error(source,"E_MODIFIED");
    runtime_error("begin var a:array of integer; var s:sequence of integer:=a; foreach var x in s do Writeln(x); end.","E_NIL");
    runtime_error("uses School; begin var a:array of integer; var s:sequence of integer:=a; MinMax(s); end.","E_NIL");
    for (const auto source:{"begin var s:sequence of int64:=Arr(1,2); end.","begin var s:sequence of integer:=new integer[1,2]; end.","begin Count(new integer[1,2]); end.","begin var a:=new List<real>; var s:sequence of integer:=a; end."}) compile_error(source,"E_TYPE");
    auto invalid=abc::compile("begin var s:sequence of integer:=Arr(1,2); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_wrap) instruction.operand=0;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    abc::ExecutionOptions options; options.instruction_limit=100; options.allocation_limit=2100;
    require(run("type R=record x:integer; end; begin var s:sequence of R:=new R[1000]; Writeln(s.Count); end.","",options)=="1000\n","Array sequence Count uses the source collection count without copying record elements");
}

void lazy_ip_sequences() {
    result("uses School; begin var c:=new CalcIP('128.0.0.1',2); var s:sequence of Addr32:=c.GenAddr; foreach var a in s do begin Writeln(a.Value); break; end; end.","128.0.0.1\n");
    result("uses School; begin var c:=new CalcIP('10.0.0.1',30); c.Network.Value:='0.0.0.0'; c.Broadcast.Value:='255.255.255.255'; var n:=0; foreach var s in c.GenAddrBin do begin Writeln(s); Inc(n); if n=2 then break; end; end.","00000000000000000000000000000000\n00000000000000000000000000000001\n");
    result("uses School; function Make:sequence of Addr32; begin var c:=new CalcIP('10.0.0.1',30); Result:=c.GenAddr; end; procedure First(s:sequence of Addr32); begin foreach var x in s do begin Writeln(x.Value); break; end; end; begin var s:=Make; First(s); Writeln(s.Count(),' ',s.ToArray[1].Value); end.","10.0.0.1\n2 10.0.0.2\n");
    result("uses School; begin var c:=new CalcIP('10.0.0.1',30); var s:=c.GenAddr; c.Network.Value:='10.0.0.10'; foreach var a in s do begin Writeln(a.Value); c.Network.Value:='10.0.0.20'; end; foreach var a in s do begin Writeln(a.Value); break; end; end.","10.0.0.11\n10.0.0.22\n10.0.0.21\n");
    result("uses School; begin var c:=new CalcIP('10.0.0.1',30); var s:=c.GenAddr; foreach var a in s do foreach var b in s do Writeln(a.Value,' ',b.Value); Writeln(s.ToArray[0]=s.ToArray[0]); end.","10.0.0.1 10.0.0.1\n10.0.0.1 10.0.0.2\n10.0.0.2 10.0.0.1\n10.0.0.2 10.0.0.2\nFalse\n");
    result("uses School; begin var c:=new CalcIP('10.0.0.1',30); var s:=c.GenAddrBin; var n:=0; foreach var bits in s do begin Writeln(bits); c.Network.Value:='10.0.0.10'; c.Broadcast.Value:='10.0.0.11'; Inc(n); end; Writeln(n); foreach var bits in s do begin Writeln(bits); break; end; end.","00001010000000000000000000000000\n00001010000000000000000000000001\n00001010000000000000000000000010\n00001010000000000000000000000011\n4\n00001010000000000000000000001010\n");
    result("begin var s:sequence of integer; Writeln(s=nil); end.","True\n");
    for (const auto source:{"begin var s:sequence of integer; foreach var x in s do Writeln(x); end.","begin var s:sequence of integer; s.Count; end.","begin var s:sequence of integer; s.ToArray; end."}) runtime_error(source,"E_NIL");
    runtime_error("uses School; begin var c:=new CalcIP('10.0.0.1',30); var s:=c.GenAddr; c.Network.Value:='255.255.255.255'; s.Count; end.","E_OVERFLOW");
    for (const auto source:{"uses School; begin var c:=new CalcIP('10.0.0.1',30); var s:sequence of string:=c.GenAddr; end.","uses School; begin var c:=new CalcIP('10.0.0.1',30); var a:array of Addr32:=c.GenAddr; end.","begin var s:sequence of integer; s[0]:=1; end.","begin var s:sequence of integer; Writeln(s[0]); end.","begin var s:=new sequence of integer; end."}) compile_error(source,"E_TYPE");
    auto invalid=abc::compile("uses School; begin var c:=new CalcIP('10.0.0.1',30); foreach var a in c.GenAddr do Writeln(a.Value); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::get_index) instruction.op=abc::Op::ref_index;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("uses School; begin var c:=new CalcIP('10.0.0.1',30); c.GenAddr.ToArray; end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_array) instruction.operand=64;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
}

void school_ip_classes() {
    std::string expected;
    std::uint32_t state=123456789;
    std::string samples="uses School; begin var a:=new Addr32('0.0.0.0'); var numbers:=Arr(";
    for (unsigned i=0;i<64;++i) {
        state=1664525U*state+1013904223U;
        if (i) samples+=",";
        samples+="longword("+std::to_string(state)+")";
        for (int byte=3;byte>=0;--byte) { if (byte!=3) expected+="."; expected+=std::to_string((state>>(byte*8))&255U); }
        expected+=" "+std::to_string(state)+"\n";
    }
    samples+="); foreach var n in numbers do begin var b:=a+n; Writeln(b.Value,' ',b.Value10); end; end.";
    result(samples,expected);
    result("uses School; begin var a:=new Addr32('192.168.1.1'); Writeln(a.Value,' ',a.Value10,' ',a.Value2); var m:=new Addr32(24); Writeln((a and m).Value,' ',(a or not m).Value,' ',(a+1).Value); Writeln(a.Value); end.","192.168.1.1 3232235777 11000000101010000000000100000001\n192.168.1.0 192.168.1.255 192.168.1.2\n192.168.1.1\n");
    result("uses School; begin var a:=new Addr32('00000001000000100000001100000100'); Writeln(a.Value,' ',a.Value10); var b:=a; b.Value:='001.002.003.004'; Writeln(a.Value,' ',b.Value2,' ',a=b); Writeln(a=new Addr32('1.2.3.4')); Writeln(a.AddrFormat(a.Value2)); end.","1.2.3.4 16909060\n001.002.003.004 00000001000000100000001100000100 True\nFalse\n00000001.00000010.00000011.00000100\n");
    result("uses School; begin var a:Addr32; Writeln(a=nil); a:=new Addr32; Writeln(a.Value10,'|',a.Value,'|',a.Value2); a.Value:='0.0.0.0'; Writeln(a); end.","True\n0||\n0.0.0.0,       00000000.00000000.00000000.00000000\n");
    result("uses School; procedure Change(a:Addr32); begin a.Value:='10.0.0.1'; end; begin var a:=new Addr32(8); Change(a); var list:=new List<Addr32>; list.Add(a); foreach var x in list do x.Value:='10.0.0.2'; Writeln(a.Value,' ',list.Contains(a)); var t:=(a,7); t.Item1.Value:='10.0.0.3'; Writeln(list[0].Value); end.","10.0.0.2 True\n10.0.0.3\n");
    result("uses School; begin var c:=new CalcIP('192.168.1.129',24); var b:byte:=c.Bitmask; Writeln(c.Address.Value,' /',b,' ',c.Hosts); Writeln(c.Netmask.Value,' ',c.Wildcard.Value); Writeln(c.Network.Value,' ',c.Broadcast.Value); Writeln(c.Hostmin.Value,' ',c.Hostmax.Value); end.","192.168.1.129 /24 254\n255.255.255.0 0.0.0.255\n192.168.1.0 192.168.1.255\n192.168.1.1 192.168.1.254\n");
    result("uses School; begin var c:=new CalcIP('10.0.0.1','255.255.255.252'); foreach var a in c.GenAddr do Write(a.Value,'|'); Writeln; foreach var s in c.GenAddrBin() do Writeln(s); c.Address.Value:='10.1.2.3'; Writeln(c.Address.Value,' ',c.Network.Value); end.","10.0.0.1|10.0.0.2|\n00001010000000000000000000000000\n00001010000000000000000000000001\n00001010000000000000000000000010\n00001010000000000000000000000011\n10.1.2.3 10.0.0.0\n");
    result("uses School; type Address=Addr32; R=record a:Addr32; end; begin var r:R; r.a:=new Address('255.255.255.255'); Writeln(r.a.Value10); var c:=CalcIP('10.0.0.2',31); Writeln(c.Hosts,' ',c.Hostmin.Value,' ',c.Hostmax.Value,' ',c.GenAddr.Length,' ',c.GenAddrBin.Length); end.","4294967295\n0 10.0.0.3 10.0.0.2 0 0\n");
    result("uses School; begin var c:=new CalcIP; Writeln(c.Address=nil,' ',c.Bitmask,' ',c.Hosts); var a:=Addr32(31); Writeln(a.Value); end.","True 0 0\n255.255.255.254\n");
    for (const auto source:{"uses School; begin var a:=new Addr32('256.1.2.3'); end.","uses School; begin var a:=new Addr32('1.2.3'); end.","uses School; begin var a:=new Addr32(' 1.2.3.4'); end.","uses School; begin var a:=new Addr32('1010'); end.","uses School; begin var c:=new CalcIP('10.0.0.1','255.0.255.0'); end.","uses School; begin var c:=new CalcIP('10.0.0.1','255.255.255.255'); end."}) runtime_error(source,"E_FORMAT");
    for (const auto source:{"uses School; begin var a:=new Addr32(0); end.","uses School; begin var a:=new Addr32(32); end.","uses School; begin var c:=new CalcIP('10.0.0.1',0); end.","uses School; begin var c:=new CalcIP('10.0.0.1',32); end."}) runtime_error(source,"E_RANGE");
    for (const auto source:{"uses School; begin var a:Addr32; Writeln(a.Value); end.","uses School; begin var a:=new Addr32(nil); end.","uses School; begin var a:=new Addr32(24); a.Value:=nil; end.","uses School; begin var a:Addr32; var b:=not a; end."}) runtime_error(source,"E_NIL");
    runtime_error("uses School; begin var a:=new Addr32('255.255.255.255'); var b:=a+1; end.","E_OVERFLOW");
    runtime_error("uses School; begin var c:=new CalcIP('10.0.0.1',1); end.","E_OVERFLOW");
    runtime_error("uses School; begin var a:=new Addr32; Writeln(a.ToString); end.","E_BOUNDS");
    runtime_error("uses School; begin var a:=new Addr32(24); a.AddrFormat('short'); end.","E_BOUNDS");
    runtime_error("uses School; begin var c:=new CalcIP('10.0.0.1',2); c.GenAddr.ToArray; end.","E_LIMIT");
    for (const auto source:{"uses School; begin var a:=new Addr32(24); a.Value2:='x'; end.","uses School; begin var c:=new CalcIP; c.Hosts:=7; end.","uses School; begin var a:=new Addr32(24); a.Value(); end.","uses School; begin var a:=new Addr32(True); end.","uses School; begin var a:=new Addr32(24); Read(a.Value); end.","uses School; begin var a:=new Addr32(24); var b:=1+a; end."}) compile_error(source,"E_TYPE");
    compile_error("begin var a:Addr32; end.","E_UNSUPPORTED");
    compile_error("uses School; begin var a:=new Addr32; a.addr10:=7; end.","E_NAME");
    auto invalid=abc::compile("uses School; begin var a:=new Addr32(24); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::school_ip) instruction.operand=255;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("uses School; begin var a:=new Addr32(24); end."); invalid.types[0].fields[2].type=abc::Type::integer;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("uses School; begin var a:=new Addr32(24); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::school_ip) instruction.operand|=256;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("uses School; begin var a:Addr32; end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::make_default) instruction.operand=1;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("uses School; begin var c:=new CalcIP('10.0.0.1',30); c.GenAddr; end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::school_ip && (instruction.operand>>8)) instruction.operand=(instruction.operand&255U)|(static_cast<std::size_t>(abc::Type::string)<<8);
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    const auto report=run("uses School; begin var c:=new CalcIP('10.0.0.1',30); Write(c.ToString); end.");
    require(report.starts_with("IP адрес (Address)                  | 10.0.0.1        | 00001010.00000000.00000000.000000  01"),"CalcIP.ToString retains labels, alignment and network/host bit separator");
    require(report.find("Префикс маски подсети (Bitmask)     | /30")!=std::string::npos && report.find("Доступно адресов для хостов (Hosts) | 2")!=std::string::npos && std::count(report.begin(),report.end(),'\n')==9,"CalcIP.ToString emits all nine source report rows");
    const auto program=abc::compile("uses School; function Text:string; begin Write('T'); Result:='1.2.3.4'; end; begin var a:Addr32; a.Value:=Text; end.");
    std::istringstream input; std::ostringstream output;
    error([&]{abc::execute(program,input,output);},"E_NIL"); require(output.str()=="T","Addr32 setter evaluates its value before the nil receiver call fails");
    abc::ExecutionOptions options; options.instruction_limit=50;
    error([&]{(void)run("uses School; begin var c:=new CalcIP('10.0.0.1',18); c.GenAddr.ToArray; end.","",options);},"E_LIMIT");
    options={}; std::size_t polls=0; options.cancelled=[&]{return ++polls>30;};
    error([&]{(void)run("uses School; begin var c:=new CalcIP('10.0.0.1',18); c.GenAddrBin.ToArray; end.","",options);},"E_CANCELLED");
}

void string_value_methods() {
    result("begin var s:='ab'; Writeln('[',s.PadLeft(5),'] [',s.PadRight(5,'0'),'] [',s.PadLeft(0),']'); Writeln(s,' ',s.PadLeft(4,'X').PadRight(6,'Y')); Writeln(''.PadLeft(3,'z')); end.","[   ab] [ab000] [ab]\nab XXabYY\nzzz\n");
    result("begin var s:='abcde'; Writeln(s.Substring(2),' ',s.Substring(1,3),'|',s.Substring(5),'|',s.Substring(5,0)); Writeln(s.Remove(2),' ',s.Remove(1,3),'|',s.Remove(5,0)); Writeln(s.Insert(0,'X'),' ',s.Insert(5,'Y'),' ',s.Insert(2,'')); Writeln(s); end.","cde bcd||\nab ae|abcde\nXabcde abcdeY abcde\nabcde\n");
    result("begin var s:='Я🌍'; Writeln(s.Length,' ',s.PadLeft(4,'0'),' ',s.Substring(1,2)); Writeln(Ord(s.Substring(1,1)[1]),' ',Ord(s.Substring(2)[1])); Writeln(Ord(''.PadRight(2,#0)[2])); end.","3 0Я🌍 🌍\n55356 57101\n0\n");
    result("begin var a:=new List<string>; a.Add('ab'); foreach var s in a do Writeln(a[0].Remove(0,0)); Writeln(a); var t:=('ab',7); Writeln(t.Item1.Insert(1,'X')); end.","ab\n[ab]\naXb\n");
    result("var s:string; function Receiver:string; begin Write('R'); Result:=s; end; function Position:integer; begin Write('P'); s:='changed'; Result:=1; end; function Text:string; begin Write('T'); Result:='X'; end; begin s:='ab'; Writeln(Receiver.Insert(Position,Text),' ',s); end.","RPTaXb changed\n");
    for (const auto source:{"begin var s:string:=nil; s.PadLeft(-1); end.","begin var s:string:=nil; s.Substring(-1); end.","begin var s:='ab'; s.Insert(-1,nil); end."}) runtime_error(source,"E_NIL");
    runtime_error("begin var s:='ab'; s.PadRight(-1); end.","E_RANGE");
    runtime_error("begin var s:='ab'; s.PadLeft(2147483647); end.","E_LIMIT");
    runtime_error("begin var s:='ab'; s.Insert(0,StringOfChar('x',1048576)); end.","E_LIMIT");
    for (const auto source:{"begin var s:='ab'; s.Substring(-1); end.","begin var s:='ab'; s.Substring(3,0); end.","begin var s:='ab'; s.Substring(1,2147483647); end.","begin var s:='ab'; s.Remove(0,-1); end.","begin var s:='ab'; s.Remove(3,0); end.","begin var s:='ab'; s.Insert(3,''); end."}) runtime_error(source,"E_BOUNDS");
    for (const auto source:{"begin var s:='ab'; s.PadLeft(3,'xx'); end.","begin var s:='ab'; s.Substring(1.5); end.","begin var s:='ab'; s.Insert(0,7); end.","begin var s:='ab'; s.Remove(); end.","begin PadLeft('ab',3); end."}) compile_error(source,source==std::string_view{"begin PadLeft('ab',3); end."} ? "E_NAME" : "E_TYPE");
}

void school_truth_tables() {
    result("uses School; function F(a,b:boolean):boolean; begin Result:=a xor b; end; begin var t:=TrueTable(F); Writeln(t.RowCount,' ',t.ColCount); TrueTablePrint(t); end.","4 3\n a b F\n -----\n 0 0 0\n 0 1 1\n 1 0 1\n 1 1 0\n");
    for (unsigned arity=2;arity<=5;++arity) {
        std::string parameters,expression;
        for (unsigned i=0;i<arity;++i) { if (i) { parameters+=","; expression+=" xor "; } const auto name=std::string(1,static_cast<char>('a'+i)); parameters+=name; expression+=name; }
        const auto source="uses School; function F("+parameters+":boolean):boolean; begin Result:="+expression+"; end; begin var t:=School.TrueTable(F); foreach var x in t do Write(Ord(x)); end.";
        std::string expected;
        for (unsigned row=0;row<(1U<<arity);++row) {
            unsigned parity=0;
            for (unsigned column=0;column<arity;++column) { const auto bit=(row>>(arity-column-1))&1U; expected+=char('0'+bit); parity^=bit; }
            expected+=char('0'+parity);
        }
        result(source,expected);
    }
    result("uses School; function F(a:array of boolean):boolean; begin Result:=True; foreach var v in a do Result:=Result and v; end; begin TrueTablePrint(TrueTable(3,F),1,'xyz'); TrueTablePrint(TrueTable(0,F)); end."," x y z F\n -------\n 1 1 1 1\n F\n -\n 1\n");
    result("uses School; var calls:integer; var first:array of boolean; function F(a:array of boolean):boolean; begin Inc(calls); if calls=1 then first:=a; a[0]:=True; Result:=a[1]; end; function Count:integer; begin Write('N'); Result:=2; end; begin var t:=TrueTable(Count,F); Writeln(calls,' ',first,' ',t[0,0],' ',t[1,0],' ',t[1,2]); end.","N4 [True,False] False False True\n");
    result("uses School; function F(a,b:boolean):boolean; begin Write(Ord(a),Ord(b),'|'); Result:=a; end; function Build:array[,] of boolean; begin Result:=TrueTable(F); end; begin var t:=Build; Writeln(t[3,2]); end.","00|01|10|11|True\n");
    result("uses School; var level:integer; function F(a,b:boolean):boolean; begin if level=0 then begin Inc(level); var t:=TrueTable(F); Dec(level); Result:=t[3,2]; end else Result:=a and b; end; begin Writeln(TrueTable(F)[0,2]); end.","True\n");
    for (const auto source:{"uses School; function F(a:integer;b:boolean):boolean; begin Result:=b; end; begin TrueTable(F); end.","uses School; function F(var a:boolean;b:boolean):boolean; begin Result:=a; end; begin TrueTable(F); end.","uses School; function F(a,b:boolean):integer; begin Result:=1; end; begin TrueTable(F); end.","uses School; function F(a:boolean):boolean; begin Result:=a; end; begin TrueTable(F); end.","uses School; function F(a,b:boolean):boolean; begin Result:=a; end; begin TrueTable(2,F); end.","uses School; function F(var a:array of boolean):boolean; begin Result:=True; end; begin TrueTable(2,F); end.","uses School; begin TrueTable(2,True); end."}) compile_error(source,"E_TYPE");
    compile_error("function F(a,b:boolean):boolean; begin Result:=a; end; begin TrueTable(F); end.","E_NAME");
    const std::string prefix="uses School; function F(a:array of boolean):boolean; begin Result:=True; end; begin TrueTable(";
    runtime_error(prefix+"-1,F); end.","E_RANGE"); runtime_error(prefix+"31,F); end.","E_RANGE"); runtime_error(prefix+"30,F); end.","E_LIMIT");
    auto invalid=abc::compile(prefix+"1,F); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::school_table_new) instruction.operand=1;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    abc::ExecutionOptions options; options.instruction_limit=100;
    error([&]{(void)run(prefix+"10,F); end.","",options);},"E_LIMIT");
}

void school_truth_table_print() {
    const std::string table="var a:=new boolean[4,3]; a[1,1]:=True; a[1,2]:=True; a[2,0]:=True; a[2,2]:=True; a[3,0]:=True; a[3,1]:=True;";
    result("uses School; begin "+table+" TrueTablePrint(a); end."," a b F\n -----\n 0 0 0\n 0 1 1\n 1 0 1\n 1 1 0\n");
    result("uses School; begin "+table+" School.TrueTablePrint(a,0,'XYZ'); end."," X Y F\n -----\n 0 0 0\n 1 1 0\n");
    result("uses School; begin "+table+" TrueTablePrint(a,1,'x'); end."," x   F\n -----\n 0 1 1\n 1 0 1\n");
    result("uses School; begin TrueTablePrint(new boolean[1,1],-7); TrueTablePrint(new boolean[0,3]); end."," F\n -\n 0\n a b F\n -----\n");
    result("uses School; begin PrintDelimDefault:='|'; TrueTablePrint(new boolean[0,3],2,'x'); PrintDelimDefault:=nil; TrueTablePrint(new boolean[0,3]); end."," x| |F\n -----\n anilbnilF\n -----\n");
    result("uses School; begin PrintDelimDefault:=''; TrueTablePrint(new boolean[0,3],2,'🌍x'); end."," 🌍F\n -----\n");
    result("uses School; var m:array[,] of boolean; function Filter:integer; begin Write('F'); SetLength(m,0,0); Result:=2; end; function Names:string; begin Write('N'); Result:='xy'; end; begin m:=new boolean[1,2]; TrueTablePrint(m,Filter,Names); Writeln(m.Length); end.","FN x F\n ---\n 0 0\n0\n");
    result("uses School; procedure TrueTablePrint(a:array[,] of boolean); begin Write('own'); end; begin TrueTablePrint(new boolean[0,1]); School.TrueTablePrint(new boolean[0,1]); end.","own F\n -\n");
    for (const auto source:{"uses School; begin TrueTablePrint(nil); end.","uses School; begin TrueTablePrint(new boolean[0,2],2,nil); end."}) runtime_error(source,"E_NIL");
    runtime_error("uses School; begin TrueTablePrint(new boolean[0,0]); end.","E_RANGE");
    runtime_error("uses School; begin TrueTablePrint(new boolean[0,1048578]); end.","E_LIMIT");
    compile_error("begin TrueTablePrint(new boolean[0,2]); end.","E_NAME");
    for (const auto source:{"uses School; begin TrueTablePrint(); end.","uses School; begin TrueTablePrint(Arr(False)); end.","uses School; begin TrueTablePrint(new integer[2,3]); end.","uses School; begin TrueTablePrint(new boolean[0,2],True); end.","uses School; begin TrueTablePrint(new boolean[0,2],2,7); end.","uses School; begin var x:=TrueTablePrint(new boolean[0,2]); end."}) compile_error(source,"E_TYPE");
    auto invalid=abc::compile("uses School; begin TrueTablePrint(new boolean[0,2]); end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::school_table_print) instruction.operand=1;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("uses School; begin TrueTablePrint(new boolean[0,2]); end.");
    invalid.types[0].element=abc::Type::integer;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    abc::ExecutionOptions options; options.instruction_limit=50;
    error([&]{(void)run("uses School; begin TrueTablePrint(new boolean[100,2],1); end.","",options);},"E_LIMIT");
    options={}; options.output_limit=10;
    error([&]{(void)run("uses School; begin TrueTablePrint(new boolean[0,3]); end.","",options);},"E_LIMIT");
    options={}; std::size_t polls=0; options.cancelled=[&]{return ++polls>30;};
    error([&]{(void)run("uses School; begin TrueTablePrint(new boolean[10000,2],1); end.","",options);},"E_CANCELLED");
}

void school_big_integer_library() {
    result("uses School; begin var u:uint64:=1; Writeln(u.Digits,' ',GCD(u)); end.","[1] 1\n");
    result("uses School; begin Writeln(Bin(-1024bi),' ',Oct(18446744073709551616bi),' ',Hex(-18446744073709551616bi)); Writeln(ToBase(18446744073709551616bi,16),' ',(-42bi).ToBase(2)); Writeln(ToBase('18446744073709551616',16),'|',ToBase('bad',16),'|',ToBase(nil,2)); end.","10000000000 2000000000000000000000 10000000000000000\n10000000000000000 0\n10000000000000000||\n");
    result("uses School; begin Writeln(DecBig('FFFFFFFFFFFFFFFFFFFFFFFF',16)); Writeln(DecBig('',2),' ',DecBig('ſ',36),' ',DecBig('ı',36)); Writeln(BinFormat(256bi,3,':')); Writeln(BinFormat(-5bi,-1),'|',BinFormat(0bi,2,nil)); end.","79228162514264337593543950335\n0 28 18\n00000000:00000001:00000000\n00000101|0000000000000000\n");
    result("uses School; begin var n:=18446744073709551616bi; Writeln(Digits(n),' ',n.Digits(16)); Writeln(n.Digits.DigitsToBigInteger=n); Writeln(Digits(-1bi),' ',Digits(0bi),' ',Digits(12bi,1)); Writeln(Digits(n,2147483647)); end.","[1,8,4,4,6,7,4,4,0,7,3,7,0,9,5,5,1,6,1,6] [1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0]\nTrue\n[] [0] []\n[4,8,4]\n");
    result("uses School; begin var a:=new List<integer>; Writeln(DigitsToBigInteger(a,0)); a.Add(-1); a.Add(-2); Writeln(a.DigitsToBigInteger(10)); a.Clear; a.Add(-3); Writeln(a.DigitsToBigInteger(-2)); end.","0\n-12\n-3\n");
    result("uses School; begin Writeln(School.GCD(Arr(-18bi,30bi,42bi))); Writeln(School.LCM(-4bi,6bi),' ',School.LCM(4bi,-6bi),' ',School.LCM(-4bi,-6bi)); Writeln(School.GCD(Arr(-42bi)),' ',School.LCM(Arr(-42bi))); Writeln(School.LCM(18446744073709551616bi,3bi)); end.","6\n-12 12 -12\n-42 -42\n55340232221128654848\n");
    result("uses School; begin Writeln(MinMax(Arr(2bi,-7bi,18446744073709551616bi))); var a:=new List<BigInteger>; Writeln(a.MinMax); a.Add(-3bi); a.Add(-1bi); Writeln(a.MinMax); end.","(-7,18446744073709551616)\n(0,0)\n(-3,-1)\n");
    for (const auto source:{"uses School; begin DecBig('2',2); end.","uses School; begin DecBig('-1',10); end.","uses School; begin DecBig(' 1',10); end."}) runtime_error(source,"E_FORMAT");
    runtime_error("uses School; begin var a:=new List<integer>; a.Add(2); DigitsToBigInteger(a,2); end.","E_RANGE");
    runtime_error("uses School; begin ToBase(nil,1); end.","E_RANGE");
    runtime_error("uses School; begin DecBig(nil,1); end.","E_RANGE");
    runtime_error("uses School; begin DecBig(nil,2); end.","E_NIL");
    runtime_error("uses School; begin var a:List<integer>; DigitsToBigInteger(a); end.","E_NIL");
    runtime_error("uses School; begin School.LCM(0bi,0bi); end.","E_DIV_ZERO");
    runtime_error("uses School; begin School.GCD(new BigInteger[0]); end.","E_RANGE");
    runtime_error("uses School; begin BinFormat(1bi,2147483647); end.","E_LIMIT");
    runtime_error("uses School; begin DecBig(StringOfChar('0',65536),2); end.","E_LIMIT");
    compile_error("uses School; begin DigitsToBigInteger(Arr(1,2)); end.","E_TYPE");
    compile_error("uses School; begin var a:integer:=DecBig('12',10); end.","E_TYPE");
    abc::ExecutionOptions options; std::size_t polls=0; options.cancelled=[&]{return ++polls>30;};
    error([&]{(void)run("uses School; begin BinFormat(1bi,10000,''); end.","",options);},"E_CANCELLED");
    options={}; options.allocation_limit=5;
    error([&]{(void)run("uses School; begin DecBig('FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF',16); end.","",options);},"E_LIMIT");
    options={}; options.instruction_limit=50;
    error([&]{(void)run("uses School; begin DecBig(StringOfChar('0',1000),2); end.","",options);},"E_LIMIT");
    auto invalid=abc::compile("uses School; begin DecBig('10',2).Digits.DigitsToBigInteger; end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::school_list) instruction.type=abc::Type::big_integer;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
}

void string_arrays() {
    result("begin Writeln(' a  b '.ToWords); Writeln(ToWords('a,b;c',',',';')); Writeln('a,b;c'.ToWords(',;')); end.","[a,b]\n[a,b,c]\n[a,b,c]\n");
    result("begin var s:='a'#9'b'#8195'c'; Writeln(s.ToWords.Length); Writeln(s.ToWords('')); var d:array of char; Writeln(s.ToWords(d)); d:=Arr(#9,#8195); Writeln(PABCSystem.ToWords(s,d)); end.","1\n[a,b,c]\n[a,b,c]\n[a,b,c]\n");
    result("begin Writeln('a,b;c'.ToWords(Arr(',',';'))); Writeln(''.ToWords.Length); var d:=new char[0]; Writeln(' a  b '.ToWords(d)); end.","[a,b,c]\n0\n[a,b]\n");
    result("begin var s:='a'#13#10#10'b'#13; var a:=s.ToLines; Writeln(a.Length); foreach var x in a do Writeln('[',x,']'); var b:=''.ToLines; Writeln(b.Length,' [',b[0],']'); end.","4\n[a]\n[]\n[b]\n[]\n1 []\n");
    result("begin var a:='a'#8232'b'; Writeln(a.ToLines.Length,' ',a.ToLines[0].Length); end.","1 3\n");
    result("begin Writeln(' 12 -3'#9'7 '.ToIntegers); Writeln(ToIntegers('12abc',1)); Writeln('1 2 tail'.ToIntegers(2)); Writeln(''.ToIntegers.Length); end.","[12,-3,7]\n[12]\n[1,2]\n0\n");
    result("begin Writeln('-21474836480'.ToIntegers); Writeln('1.5 -2e1'#9'0.25'.ToReals); Writeln(ToReals('1,5 2,25',',')); Writeln(' '#9#10#13.ToReals.Length); end.","[-2147483648,0]\n[1.5,-20,0.25]\n[1.5,2.25]\n0\n");
    result("begin var s:string:=nil; Writeln(s.ToIntegers(0)); end.","[]\n");
    result("var trace:string; function S:string; begin trace:=trace+'S'; Result:='a,b'; end; function D:string; begin trace:=trace+'D'; Result:=','; end; begin Writeln(S().ToWords(D()),' ',trace); end.","[a,b] SD\n");
    for (const auto* name:{"ToWords","ToLines","ToIntegers","ToReals"})
        runtime_error(std::string("begin var s:string:=nil; s.")+name+"; end.","E_NIL");
    runtime_error("begin var s:='a b'; var d:string:=nil; s.ToWords(d); end.","E_NIL");
    runtime_error("begin var s:='12abc'; s.ToIntegers; end.","E_FORMAT");
    runtime_error("begin var s:='   '; s.ToIntegers; end.","E_FORMAT");
    runtime_error("begin var s:='12'; s.ToIntegers(2); end.","E_FORMAT");
    runtime_error("begin var s:string:=nil; s.ToIntegers(-1); end.","E_RANGE");
    runtime_error("begin var s:string:=nil; s.ToIntegers(2147483647); end.","E_LIMIT");
    runtime_error("begin var s:string:=''; s.ToReals(''); end.","E_RANGE");
    runtime_error("begin var s:string:=nil; s.ToReals(''); end.","E_RANGE");
    runtime_error("begin var s:='1'#11'2'; s.ToReals; end.","E_FORMAT");
    for (const auto source:{"begin var s:='a b'; s.ToWords(nil); end.","begin var s:='a b'; s.ToWords(Arr(1,2)); end.",
        "begin var s:='a b'; s.ToWords(new char[1,2]); end.","begin var s:='a b'; s.ToWords(',;','/'); end.",
        "begin var s:='a b'; s.ToLines(1); end.","begin var s:='1 2'; s.ToIntegers(2.0); end.","begin var s:='1 2'; s.ToReals(2); end."}) compile_error(source,"E_TYPE");
    auto program=abc::compile("begin var a:='a b'.ToWords; end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::string_array) instruction.operand=99;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin var a:='a b'.ToWords; end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::string_array) instruction.operand=static_cast<std::size_t>(abc::StringArray::words_array);
    error([&]{abc::verify(program);},"E_BYTECODE");
    abc::ExecutionOptions options; options.allocation_limit=5;
    error([&]{(void)run("begin var a:='a b c d e f'.ToWords; end.","",options);},"E_LIMIT");
    options.allocation_limit=1'048'576; std::size_t polls=0; options.cancelled=[&]{return ++polls>30;};
    error([&]{(void)run("begin var a:=StringOfChar(' ',10000).ToWords; end.","",options);},"E_CANCELLED");
}

void string_cursor_input() {
    result("begin Writeln('bad'.ToInteger(7),' ','42'.ToInteger(7),' ',ToInteger('bad',8)); Writeln('bad'.ToReal(7.5),' ','1.5'.ToReal(7),' ',ToReal('bad',8)); var s:string:=nil; Writeln(s.ToReal(9)); end.","7 42 8\n7.5 1.5 8\n9\n");
    result("var calls:integer; function F:integer; begin Inc(calls); Result:=7; end; begin Writeln('42'.ToInteger(F()),' ',calls); end.","42 1\n");
    runtime_error("begin var s:string:=nil; s.ToInteger(7); end.","E_NIL");
    result("begin var s:='12 3.5 word'; var p:=0; Writeln(s.ReadInteger(p),' ',p); Writeln(s.ReadReal(p),' ',p); Writeln(s.ReadWord(p),' ',p); end.","12 2\n3.5 6\nword 11\n");
    result("begin var s:='12abc'; var p:=0; Writeln(ReadInteger(s,p),' ',p); Writeln(PABCSystem.ReadWord(s,p),' ',p); end.","12 2\nabc 5\n");
    result("begin Writeln('42'.ToInteger,' ',ToInteger('7'),' ',PABCSystem.ToInteger('8')); Writeln('1.5'.ToReal,' ','1,5'.ToReal(','),' ',ToReal('1,234.5','.')); end.","42 7 8\n1.5 1.5 1234.5\n");
    result("begin Writeln('42'.IsInteger,' ','bad'.IsInteger(),' ','1.5'.IsReal,' ','1,5'.IsReal()); var s:string:=nil; Writeln(s.IsReal,' ',StrToReal(s)); end.","True False True False\nFalse 0\n");
    result("function ToInteger(s:string):integer; begin Result:=99; end; begin Writeln(ToInteger('7'),' ','42'.ToInteger,' ',PABCSystem.ToInteger('7')); end.","99 42 7\n");
    result("begin var s:=#8195'🌍 x'; var p:=0; Writeln(s.ReadWord(p),' ',p); Writeln(s.ReadWord(p),' ',p); end.","🌍 3\nx 5\n");
    runtime_error("begin var s:string:=nil; s.ToReal; end.","E_ARGUMENT");
    runtime_error("begin var s:string:=nil; s.IsInteger; end.","E_NIL");
    runtime_error("begin ToReal('bad'); end.","E_FORMAT");
    runtime_error("begin var s:='bad'; var p:=0; s.ReadReal(p); end.","E_FORMAT");
    runtime_error("begin var s:='12'; var p:=-1; s.ReadInteger(p); end.","E_BOUNDS");
    runtime_error("begin var s:='12'; var p:=2147483647; s.ReadInteger(p); end.","E_OVERFLOW");
    runtime_error("begin var s:='12'; var p:=3; s.ReadWord(p); end.","E_BOUNDS");
    runtime_error("begin var s:=''; var l:=new List<integer>; l.Add(0); foreach var x in l do s.ReadWord(l[0]); end.","E_MODIFIED");
    result("begin var s:=''; var p:=0; Writeln('[',s.ReadWord(p),'] ',p); end.","[] 0\n");
    for (const auto source:{"begin var s:='12'; var p:int64; s.ReadInteger(p); end.","begin var s:='12'; s.ReadWord(0); end.",
        "begin var s:='12'; for var p:=0 to 1 do s.ReadInteger(p); end.","begin Writeln('12'.IsInteger(1)); end.",
        "begin Writeln('1.5'.ToReal(true)); end.","begin Writeln('12'.ToInteger(true)); end."}) compile_error(source,"E_TYPE");
    result("begin var p:=1; Writeln(ReadIntegerFromString('  -42,7',p),' ',p); Writeln('[',ReadWordFromString('  -42,7',p),'] ',p); end.","-42 6\n[,7] 8\n");
    result("begin var p:=1; Writeln(PABCSystem.ReadIntegerFromString('12abc',p),' ',p); Writeln(ReadWordFromString('12abc',p),' ',p); end.","12 3\nabc 6\n");
    result("begin var p:=1; var s:='-21474836480'; Writeln(ReadIntegerFromString(s,p),' ',p); Writeln(ReadIntegerFromString(s,p),' ',p); end.","-2147483648 12\n0 13\n");
    result("begin var p:=1; var s:='1.5 tail'; Writeln(ReadRealFromString(s,p),' ',p); Writeln(StringIsEmpty(s,p),' ',p); Writeln(ReadWordFromString(s,p),' ',p); Writeln(StringIsEmpty(s,p),' ',p); end.","1.5 4\nFalse 5\ntail 9\nTrue 9\n");
    result("begin var p:=1; var s:=#8195'🌍 x'; Writeln(ReadWordFromString(s,p),' ',p); Writeln(StringIsEmpty(s,p),' ',p); Writeln(ReadWordFromString(s,p),' ',p); Writeln(StringIsEmpty(s,p),' ',p); end.","🌍 4\nFalse 5\nx 6\nTrue 6\n");
    result("begin var p:=1; Writeln('[',ReadWordFromString('',p),'] ',p); p:=2147483647; Writeln(StringIsEmpty('',p),' ',p); end.","[] 1\nTrue 2147483647\n");
    result("begin var p:=1; var n:=41; Writeln(TryReadIntegerFromString('bad 7',p,n),' ',p,' ',n); p:=5; Writeln(TryReadIntegerFromString('bad 7',p,n),' ',p,' ',n); end.","False 1 41\nTrue 6 7\n");
    result("begin var p:=1; var n:real:=7; Writeln(TryReadRealFromString('bad 1.5',p,n),' ',p,' ',n); p:=5; Writeln(TryReadRealFromString('bad 1.5',p,n),' ',p,' ',n); end.","False 1 0\nTrue 8 1.5\n");
    result("begin var p:=1; var n:=7; Writeln(TryReadIntegerFromString('-21474836480',p,n),' ',p,' ',n); Writeln(TryReadIntegerFromString('',p,n),' ',p,' ',n); end.","False 1 7\nFalse 1 7\n");
    result("begin var p:=1; Writeln(TryReadIntegerFromString('42',p,p),' ',p); p:=1; Writeln(TryReadIntegerFromString('bad',p,p),' ',p); end.","True 42\nFalse 1\n");
    result("begin var l:=new List<integer>; l.Add(2); foreach var x in l do Writeln(StringIsEmpty('a',l[0]),' ',x); end.","True 2\n");
    result("begin var p:=1; var l:=new List<integer>; l.Add(7); foreach var x in l do Writeln(TryReadIntegerFromString('bad',p,l[0]),' ',x,' ',p); end.","False 7 1\n");
    runtime_error("begin var l:=new List<integer>; l.Add(1); var n:integer; foreach var x in l do TryReadIntegerFromString('bad',l[0],n); end.","E_MODIFIED");
    runtime_error("begin var p:=1; var l:=new List<real>; l.Add(7); foreach var x in l do TryReadRealFromString('bad',p,l[0]); end.","E_MODIFIED");
    runtime_error("begin var p:=1; ReadIntegerFromString('2147483648',p); end.","E_OVERFLOW");
    runtime_error("begin var p:=1; ReadIntegerFromString('x',p); end.","E_FORMAT");
    runtime_error("begin var p:=100; ReadIntegerFromString('x',p); end.","E_FORMAT");
    runtime_error("begin var p:=100; ReadWordFromString('x',p); end.","E_BOUNDS");
    runtime_error("begin var p:=0; StringIsEmpty('',p); end.","E_BOUNDS");
    runtime_error("begin var p:=0; ReadIntegerFromString('',p); end.","E_BOUNDS");
    runtime_error("begin var p:=1; ReadRealFromString('x',p); end.","E_FORMAT");
    for (const auto* name:{"ReadWordFromString","ReadIntegerFromString","ReadRealFromString","StringIsEmpty"})
        runtime_error(std::string("begin var p:=1; ")+name+"(nil,p); end.","E_NIL");
    for (const auto source:{"begin ReadWordFromString('x',1); end.","begin var p:int64; ReadWordFromString('x',p); end.",
        "begin var p:integer; var n:real; TryReadIntegerFromString('1',p,n); end.","begin var p,n:integer; TryReadRealFromString('1',p,n); end.",
        "begin var p:integer; TryReadIntegerFromString('1',p,2); end.","begin for var p:=1 to 2 do ReadIntegerFromString('1',p); end."}) compile_error(source,"E_TYPE");
    auto program=abc::compile("begin var p:=1; Writeln(ReadIntegerFromString('1',p)); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::string_read) instruction.operand=99;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin var p:=1; Writeln(ReadIntegerFromString('1',p)); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::string_read) instruction.type=abc::Type::real;
    error([&]{abc::verify(program);},"E_BYTECODE");
    abc::ExecutionOptions options; std::size_t polls=0; options.cancelled=[&]{return ++polls>20;};
    error([&]{(void)run("begin var p:=1; ReadIntegerFromString(StringOfChar(' ',10000)+'1',p); end.","",options);},"E_CANCELLED");
}

void string_conversions() {
    result("begin var n:=7; var r:real:=7; Writeln('bad'.TryToInteger(n),' ',n); Writeln('bad'.TryToReal(r),' ',r); Writeln('42'.TryToInteger(n),' ',n); end.","False 7\nFalse 0\nTrue 42\n");
    compile_error("begin var s:='42'; for var n:=1 to 2 do s.TryToInteger(n); end.","E_TYPE");
    result("begin var s:string; Str(MaxUInt64,s); Writeln(s); Str(1.5,s); Writeln(s); Str('Я',s); Writeln(s); Str(nil,s); Writeln(s=nil); Str(1.5:7:2,s); Writeln('[',s,']'); end.","18446744073709551615\n1.5\nЯ\nTrue\n[   1.50]\n");
    result("begin var s:string; var b:byte:=255; Str(b,s); Writeln(s); PABCSystem.Str(-2147483648,s); Writeln(s); end.","255\n-2147483648\n");
    result("var a:array of string; function Idx:integer; begin a[0]:='after'; Result:=1; end; begin a:=Arr('before',''); Str(a[0],a[Idx()]); Writeln(a[0],' ',a[1]); end.","after before\n");
    result("begin var n:=7; var e:=9; Val('bad',n,e); Writeln(n,' ',e); Val('2147483648',n,e); Writeln(n,' ',e); Val(' -2147483648 ',n,e); Writeln(n,' ',e); end.","7 1\n7 1\n-2147483648 0\n");
    result("begin var n:=7; Val('42',n,n); Writeln(n); Val('bad',n,n); Writeln(n); end.","0\n1\n");
    result("begin var n:=7; Writeln(TryStrToInt(#8195'42'#160,n),' ',n); Writeln(TryStrToInt('bad',n),' ',n); Writeln(TryStrToInt('2'#0,n),' ',n); end.","True 42\nFalse 42\nFalse 42\n");
    result("begin var n:int64:=7; Writeln(TryStrToInt64(#160'42',n),' ',n); Writeln(TryStrToInt64(' +42 '#0,n),' ',n); Writeln(TryStrToInt64(nil,n),' ',n); end.","False 0\nTrue 42\nFalse 0\n");
    result("begin var n:real:=7; Writeln(TryStrToReal('1.5e2',n),' ',n); Writeln(TryStrToFloat('1,234',n),' ',n); Writeln(TryStrToReal(nil,n),' ',n); Writeln(PABCSystem.TryStrToFloat('1e-999',n),' ',n); end.","True 150\nFalse 0\nFalse 0\nTrue 0\n");
    for (const auto& [type,edge,bad]:{std::array<std::string,3>{"byte","255","256"},{"shortint","-128","-129"},
        {"smallint","-32768","32768"},{"word","65535","65536"},{"longword","4294967295","4294967296"},
        {"int64","9223372036854775807","9223372036854775808"},{"uint64","18446744073709551615","18446744073709551616"}})
        result("begin var n:"+type+"; var e:integer; Val('"+edge+"',n,e); Writeln(n,' ',e); Val('"+bad+"',n,e); Writeln(n,' ',e); end.",edge+" 0\n0 1\n");
    result("begin var n:uint64; var e:integer; Val('-000',n,e); Writeln(n,' ',e); Val('-1',n,e); Writeln(n,' ',e); Val('42 '#0,n,e); Writeln(n,' ',e); end.","0 0\n0 1\n42 0\n");
    result("begin var n:real:=7; var e:integer; Val('bad',n,e); Writeln(n,' ',e); Val(' .5 ',n,e); Writeln(n,' ',e); Val(nil,n,e); Writeln(n,' ',e); end.","0 1\n0.5 0\n0 1\n");
    result("begin var l:=new List<integer>; l.Add(7); foreach var x in l do Writeln(TryStrToInt('bad',l[0]),' ',x); end.","False 7\n");
    runtime_error("begin var l:=new List<int64>; l.Add(7); foreach var x in l do TryStrToInt64('bad',l[0]); end.","E_MODIFIED");
    runtime_error("begin var n:integer; TryStrToInt(nil,n); end.","E_NIL");
    runtime_error("begin var n,e:integer; Val(nil,n,e); end.","E_NIL");
    for (const auto source:{"begin var s:string; Str(true,s); end.","begin var s:string; Str(Arr(1),s); end.",
        "begin var s:string; Str(1,1); end.","begin var n:integer; Str(1,n); end.","begin var n:integer; TryStrToInt64('1',n); end.",
        "begin var n:int64; TryStrToReal('1',n); end.","begin TryStrToInt('1',2); end.","begin var n:boolean; var e:integer; Val('1',n,e); end.",
        "begin var n:integer; var e:int64; Val('1',n,e); end.","begin var n:integer; Val('1',n,2); end.",
        "begin for var n:=1 to 2 do TryStrToInt('1',n); end.","begin var n:integer; for var e:=1 to 2 do Val('1',n,e); end."}) compile_error(source,"E_TYPE");
    for (const auto op:{abc::Op::convert_string,abc::Op::try_parse,abc::Op::val}) {
        const auto source=op==abc::Op::convert_string ? "begin var s:string; Str(1,s); end." : op==abc::Op::try_parse
            ? "begin var n:integer; TryStrToInt('1',n); end." : "begin var n,e:integer; Val('1',n,e); end.";
        auto program=abc::compile(source);
        for (auto& instruction:program.code) if (instruction.op==op) instruction.operand=1;
        error([&]{abc::verify(program);},"E_BYTECODE");
    }
}

void try_console_read() {
    {
        struct BrokenInput:std::streambuf { int_type underflow() override {throw std::ios_base::failure("input failure");} } buffer;
        std::istream failed(&buffer); failed.exceptions(std::ios::badbit); std::ostringstream output;
        abc::execute(abc::compile("begin var n:=5; Writeln(TryRead(n),' ',n); end."),failed,output);
        require(output.str()=="False 5\n","TryRead catches host input failures and preserves the target");
        struct BrokenOutput:std::streambuf { std::streamsize xsputn(const char*,std::streamsize) override {return 0;} } output_buffer;
        std::ostream broken(&output_buffer); broken.exceptions(std::ios::badbit|std::ios::failbit); std::istringstream input("7");
        abc::execute(abc::compile("begin var n:integer; if TryRead(n,'N') then Writeln(1 div 0); end."),input,broken);
        require(input.tellg()==std::streampos{0},"A caught prompt write failure does not consume input");
    }
    result("begin var n:=41; Writeln(TryRead(n),' ',n); Writeln(TryRead(n),' ',n); Writeln('[',ReadlnString,']'); Writeln(TryRead(n),' ',n); end.","False 41\nTrue 9\n[ tail]\nFalse 9\n","bad 9 tail\n");
    result("begin var n:real:=2.5; Writeln(TryRead(n),' ',n); Writeln(TryRead(n),' ',n); end.","False 2.5\nTrue 150\n","NaN 1.5e2\n");
    result("begin var b:boolean:=true; Writeln(TryRead(b),' ',b); Writeln(TryRead(b),' ',b); Writeln(TryRead(b),' ',b); end.","False True\nTrue False\nTrue True\n","1 false TRUE\n");
    for (const auto& [type,edge,bad]:{std::array<std::string,3>{"byte","255","256"},{"shortint","-128","-129"},
        {"smallint","-32768","32768"},{"word","65535","65536"},{"integer","2147483647","2147483648"},
        {"longword","4294967295","4294967296"},{"int64","9223372036854775807","9223372036854775808"},
        {"uint64","18446744073709551615","18446744073709551616"}})
        result("begin var n:"+type+"; Writeln(PABCSystem.TryRead(n),' ',n); Writeln(TryRead(n),' ',n); end.","True "+edge+"\nFalse "+edge+"\n",edge+" "+bad);
    result("begin PrintDelimDefault:='|'; var n:=1; Writeln(TryRead(n,'N'),' ',n); Writeln(TryRead(n,''),' ',n); Writeln(TryRead(n,nil),' ',n); end.","N|True 7\nTrue 8\nnil|False 8\n","7 8 bad");
    result("var a:array of integer; var calls:integer; function Idx:integer; begin Inc(calls); Result:=0; end; function Msg:string; begin SetLength(a,0); Result:=''; end; begin a:=Arr(1); var old:=a; Writeln(TryRead(a[Idx()],Msg()),' ',a.Length,' ',old[0],' ',calls); end.","True 0 7 1\n","7");
    result("begin var l:=new List<integer>; l.Add(1); foreach var x in l do Writeln(TryRead(l[0]),' ',x); end.","False 1\n","bad");
    result("begin var n:=1; Writeln(TryRead(n),' ',n); Writeln(TryRead(n),' ',n); end.","False 1\nTrue 7\n","\xff\n7");
    runtime_error("begin var a:array of integer; TryRead(a[0],'N'); end.","E_NIL");
    runtime_error("function Msg:string; begin var n:=1 div 0; Result:=''; end; begin var n:integer; TryRead(n,Msg()); end.","E_DIV_ZERO");
    error([&]{(void)run("begin var l:=new List<integer>; l.Add(1); foreach var x in l do TryRead(l[0]); end.","7");},"E_MODIFIED");
    for (const auto source:{"begin TryRead(); end.","begin TryRead(1); end.","begin var s:string; TryRead(s); end.","begin var c:char; TryRead(c); end.",
        "begin var n:integer; TryRead(n,1); end.","begin var n:integer; TryRead(n,'',2); end.","begin for var n:=1 to 2 do TryRead(n); end."}) compile_error(source,"E_TYPE");
    auto program=abc::compile("begin var n:integer; TryRead(n); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::try_read) instruction.type=abc::Type::string;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin var n:integer; TryRead(n); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::try_read) instruction.operand=1;
    error([&]{abc::verify(program);},"E_BYTECODE");
    abc::ExecutionOptions options; options.output_limit=1;
    error([&]{(void)run("begin var n:integer; TryRead(n,'N'); end.","7",options);},"E_LIMIT");
    options.output_limit=1'048'576; std::size_t polls=0; options.cancelled=[&]{return ++polls>10;};
    error([&]{(void)run("begin var n:integer; TryRead(n); end.",std::string(1000,'1'),options);},"E_CANCELLED");
}

void structural_output() {
    result("begin Print(1,2); Println(3,4); Print; Println; Println(); end.","1 2 3 4\n\n\n");
    result("begin PrintDelimDefault:='|'; Print(1,2); Println(3,4); PrintDelimDefault:=''; Print(5,6); Println(7,8); end.","1|2|3|4\n5678\n");
    result("begin PrintDelimDefault:=nil; Print(1); Println(2,3); Println(4); end.","1nil2nil3\n4\n");
    result("procedure Change(var s:string); begin s:='/'; end; begin Change(PrintDelimDefault); Println(1,2); PABCSystem.PrintDelimDefault:=';'; PABCSystem.Print(3,4); PABCSystem.Println; end.","1/2\n3;4;\n");
    result("procedure Say; begin PrintDelimDefault:='|'; Println(1,2); var n:=7; Writeln(n); end; begin Say; Println(3,4); end.","1|2\n7\n3|4\n");
    result("var PrintDelimDefault:string:='local'; begin Println(1,2); Writeln(PrintDelimDefault); PABCSystem.PrintDelimDefault:='!'; Println(3,4); end.","1 2\nlocal\n3!4\n");
    result("procedure Print(x:integer); begin Writeln('own',x); end; begin Print(7); PABCSystem.Print(8); PABCSystem.Println(); end.","own7\n8 \n");
    result("begin Println(Arr(1,2),new integer[0,3]); Println(1.5:5:1,7:3); end.","[1,2] [[]]\n  1.5   7\n");
    result("begin PrintDelimDefault:='|'; var n:=ReadInteger('N'); Println(n,n); end.","N|7|7\n","7\n");
    result("begin PrintDelimDefault:=nil; var n:=ReadInteger(''); Writeln(n); end.","nil7\n","7\n");
    result("function Change:integer; begin PrintDelimDefault:='|'; Result:=2; end; begin Println(PrintDelimDefault,Change()); end."," |2\n");
    result("begin PrintDelimDefault:=#57101''; Print(#55356); PrintDelimDefault:=''; Println; end.","🌍\n");
    result("var x:integer:=ReadInteger('first'); begin PrintDelimDefault:='|'; Println(x,ReadInteger('second')); end.","first second|1|2\n","1\n2\n");
    runtime_error("begin PrintDelimDefault:=StringOfChar('x',1048576); Print(1); end.","E_LIMIT");
    compile_error("begin PrintDelimDefault:=1; end.","E_TYPE");
    compile_error("begin PrintDelimDefault(); end.","E_NAME");
    compile_error("begin var n:=Println(1); end.","E_TYPE");
    {
        const auto program=abc::compile("begin Print(1); end."); std::istringstream in; std::ostringstream a,b;
        abc::execute(program,in,a); abc::execute(program,in,b);
        require(a.str()=="1 " && b.str()=="1 ","Print delimiter state is initialized for every execution");
        auto invalid=program; invalid.print_delimiter=invalid.locals.size();
        error([&]{abc::verify(invalid);},"E_BYTECODE");
        invalid=program; invalid.locals[*invalid.print_delimiter].type=abc::Type::integer;
        error([&]{abc::verify(invalid);},"E_BYTECODE");
        invalid=program; invalid.locals[*invalid.print_delimiter].global=false;
        error([&]{abc::verify(invalid);},"E_BYTECODE");
        invalid=program; for (auto& instruction:invalid.code) if (instruction.op==abc::Op::print_output) instruction.operand=4;
        error([&]{abc::verify(invalid);},"E_BYTECODE");
    }
    result("begin Writeln('[',7:3,'] [',1.5:6:2,'] [','Я':3,'] [',true:6,'] [',nil:4,']'); end.","[  7] [  1.50] [  Я] [  True] [ nil]\n");
    result("begin Writeln('[','🌍':4,'] [',MaxUInt64:0,'] [',1.5:-6:-2,']'); end.","[  🌍] [18446744073709551615] [1.50  ]\n");
    result("type R=record x:integer; end; begin var r:R; r.x:=7; Writeln('[',r:5,'] [',Arr(1,2):7,']'); end.","[  (7)] [  [1,2]]\n");
    result("var trace:string; function V:real; begin trace:=trace+'V'; Result:=1.5; end; function W:integer; begin trace:=trace+'W'; Result:=5; end; function D:integer; begin trace:=trace+'D'; Result:=1; end; begin Writeln(V():W():D(),'|',trace); end.","  1.5|VWD\n");
    result("function FormatValue(x,w:integer):string; begin Result:='own'; end; begin Writeln(FormatValue(7,3),'|',7:3); end.","own|  7\n");
    result("var a:array of integer; function Change:integer; begin a[0]:=7; Result:=2; end; begin a:=Arr(1); Writeln(a:0,' ',Change()); end.","[1] 2\n");
    compile_error("begin Writeln('never',1:0:2); end.","E_TYPE");
    compile_error("begin Writeln('x':0:2); end.","E_TYPE");
    compile_error("begin Writeln(1:1.5); end.","E_TYPE");
    compile_error("begin var n:integer; Read(n:3); end.","E_SYNTAX");
    compile_error("begin ObjectToString(1:3); end.","E_SYNTAX");
    runtime_error("begin Writeln(1:-1); end.","E_RANGE");
    runtime_error("begin Writeln(1.5:0:-2147483648); end.","E_OVERFLOW");
    {
        std::istringstream in; std::ostringstream out;
        error([&]{abc::execute(abc::compile("begin Writeln('must not print',1:-1); end."),in,out);},"E_RANGE");
        require(out.str().empty(),"Formatted values are evaluated before the enclosing output call");
    }
    result("type R=record x:integer; end; begin var r:R; r.x:=7; Writeln(r,'|',Arr(1,2),'|',nil); end.","(7)|[1,2]|nil\n");
    result("var a:array of integer; function Change:integer; begin a[0]:=7; Result:=2; end; begin a:=Arr(1); Writeln(a,' ',Change()); end.","[7] 2\n");
    result("type R=record x:integer; end; var r:R; function Change:integer; begin r.x:=7; Result:=2; end; begin r.x:=1; Writeln(r,' ',Change()); end.","(1) 2\n");
    result("uses Collections; begin Writeln('never'); Writeln(new Stack<integer>); end.","never\n\n");
    result("begin Writeln(ObjectToString(7),'|',ObjectToString(true),'|',ObjectToString(nil),'|',PABCSystem.ObjectToString('🌍')); end.","7|True|nil|🌍\n");
    result("type R=record x:integer; s:string; a:array of integer; end; begin var r:R; r.x:=4; r.s:='Я'; r.a:=Arr(1,2); Writeln(ObjectToString(r)); Writeln('[',FormatValue(r,16),']'); end.","(4,Я,[1,2])\n[     (4,Я,[1,2])]\n");
    result("type E=record end; type R=record e:E; b:boolean; end; begin var r:R; Writeln(ObjectToString(r)); end.","((),False)\n");
    result("begin var a:array of integer; var l:List<integer>; Writeln(ObjectToString(a),'|',ObjectToString(l),'|',ObjectToString(new integer[0])); Writeln(FormatValue(nil,5)); end.","nil|nil|[]\n  nil\n");
    result("begin var m:=new integer[2,2]; m[0,1]:=7; Writeln(ObjectToString(m)); Writeln(ObjectToString(new integer[0,5]),'|',ObjectToString(new integer[3,0])); end.","[[0,7],[0,0]]\n[[]]|[[]]\n");
    result("begin var a:=Arr(Arr(1,2),Arr(3)); Writeln(ObjectToString(a)); var l:=new List<string>; l.Add(nil); l.Add('x'); Writeln(ObjectToString(l),' ',l.Count()); end.","[[1,2],[3]]\n[nil,x] 2\n");
    result("uses Arrays; type R=record x:integer; end; begin var a:=new R[2]; a[0].x:=7; WritelnArray(a,'|'); var m:=new R[1,2]; m[0,1].x:=8; WriteMatrix(m,4); m.Write('/'); end.","(7)|(0)\n (0)  (8) \n(0)/(8)/\n");
    result("uses Arrays; begin WritelnArray(Arr(Arr(1,2),Arr(3)),'|'); end.","[1,2]|[3]\n");
    result("begin Writeln(PABCSystem.FormatValue(Arr(1,2),7)); end.","  [1,2]\n");
    for (const auto count:{99,100,101,102}) {
        const auto expected=[&](int n,bool trim) { std::string text="["; for (int i=0;i<n;++i) { if (i) text+=','; text+='0'; } if (trim) text+=",..."; return text+"]\n"; };
        result("begin Writeln(ObjectToString(new integer["+std::to_string(count)+"])); end.",expected(count>100 ? 99 : count,count>100));
        result("begin var l:=new List<integer>; for var i:=1 to "+std::to_string(count)+" do l.Add(0); Writeln(ObjectToString(l)); end.",expected(count>101 ? 100 : count,count>101));
    }
    result("begin var a:=new integer[101,1]; var s:=ObjectToString(a); Writeln(s.Length,' ',s[s.Length-3],s[s.Length-2],s[s.Length-1]); end.","401 ...\n");
    runtime_error("begin FormatValue(Arr(1),-1); end.","E_RANGE");
    runtime_error("begin FormatValue(Arr(1),2147483647); end.","E_LIMIT");
    runtime_error("begin ObjectToString(Arr(StringOfChar('x',600000),StringOfChar('y',600000))); end.","E_LIMIT");
    compile_error("begin ObjectToString(1,2); end.","E_TYPE");
    compile_error("begin FormatValue(Arr(1),0,2); end.","E_TYPE");
    result("uses Collections; begin var s:=new Stack<integer>; ObjectToString(s); end.","");
    compile_error("type R=record f:Text; end; begin var r:R; ObjectToString(r); end.","E_UNSUPPORTED");
    auto program=abc::compile("begin Writeln(ObjectToString(Arr(1))); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::object_text) instruction.operand=3;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin Writeln(ObjectToString(Arr(1))); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::object_text) instruction.type=abc::Type::text_file;
    error([&]{abc::verify(program);},"E_BYTECODE");
}

void bilingual_source_diagnostics() {
    struct Case {std::string_view source,code,english,russian;};
    for (const auto& item:std::initializer_list<Case>{
        {"begin var n:integer:='ab'; end.","E_TYPE","Cannot assign","Нельзя присвоить значение типа"},
        {"begin var n:byte:=256; end.","E_RANGE","Constant is outside","Константа находится вне диапазона"},
        {"function F(x integer):integer; begin Result:=x; end; begin end.","E_SYNTAX","Expected ':'","Ожидалось ':'"},
        {"begin if 1 then Write(1); end.","E_TYPE","Condition must","Условие должно"},
        {"begin var n:=1; var n:=2; end.","E_DUPLICATE","Duplicate name","Повторное имя 'n'"},
        {"uses GraphABCHelper; begin end.","E_UNSUPPORTED","Unit is not ported","Модуль пока не перенесён: 'graphabchelper'"},
        {"const n=1; begin n:=2; end.","E_TYPE","Assignment target","Левая часть присваивания"},
        {"begin var a:=new integer[2](1); end.","E_TYPE","Array initializer element","Число элементов инициализатора"},
        {"function F(a,b:real):real; begin Result:=a+b; end; begin Zip(Seq(1),Seq(2),F); end.","E_TYPE","Zip function parameters","Параметры функции Zip"},
        {"function F(n:integer):integer; begin Result:=n; end; begin Seq(1).TakeWhile(F); end.","E_TYPE","Sequence function requires","Функция должна принимать"},
        {"begin Writeln(True+1); end.","E_TYPE","Incompatible operands","Несовместимые операнды"},
        {"begin var n:=1\n Writeln(n); end.","E_SYNTAX","Expected ';'","Между операторами ожидается"}
    }) {
        try { (void)abc::compile(item.source); require(false,"Expected a bilingual source diagnostic"); }
        catch (const abc::Error& caught) {
            require(caught.code==item.code && std::string_view(caught.what()).find(item.english)!=std::string_view::npos
                && caught.russian.find(item.russian)!=std::string::npos,"Source diagnostics retain code and detailed English/Russian text");
        }
    }
    try {(void)abc::compile("begin\n  отсутствует:=1;\nend."); require(false,"Expected an unknown Unicode name");}
    catch (const abc::Error& caught) {
        require(abc::format_diagnostic(caught,"Тест.pas")=="Тест.pas:2:3: E_NAME\nEN: Unknown name 'отсутствует'\nRU: Неизвестное имя 'отсутствует'\n",
            "Source localization preserves Unicode identifiers, source file and token position");
    }
    try {(void)abc::compile(std::string("begin ")+char(0xff)+" end."); require(false,"Expected invalid UTF-8");}
    catch (const abc::Error& caught) {
        require(caught.code=="E_ENCODING" && caught.russian=="Исходный текст должен быть в кодировке UTF-8","Invalid UTF-8 source has bilingual encoding diagnostic");
    }
    const abc::Error supplied("E_TYPE",{},"Custom English","Особый текст");
    require(std::string_view(supplied.what())=="Custom English" && supplied.russian=="Особый текст","An explicit Russian diagnostic is preserved");
    const abc::Error internal("E_BYTECODE",{},"Future verifier invariant");
    require(std::string_view(internal.what())=="Future verifier invariant" && internal.russian=="Некорректный байт-код: выполнение невозможно",
        "Unknown verifier details retain English and a localized category");
}

void sequence_prefix_predicates_library() {
    for (const bool stored:{false,true}) for (const bool indexed:{false,true}) {
        const auto program=abc::compile(indexed
            ? "function No(n,i:integer):boolean; begin Result:=False; end; begin var f:=No; Seq(1).SkipWhile(No).Count; end."
            : "function No(n:integer):boolean; begin Result:=False; end; begin var f:=No; Seq(1).SkipWhile(No).Count; end.");
        abc::Type type=abc::Type::invalid;
        for (std::size_t i=0;i<program.types.size();++i)
            if (program.types[i].kind==abc::CompoundKind::sequence && program.types[i].element==abc::Type::integer)
                type=static_cast<abc::Type>(64+i);
        abc::Values values{program,1000}; unsigned calls=0;
        values.invoke=[&](std::size_t,std::span<const abc::Value>)->abc::Value {++calls; return false;};
        const auto source=abc::sequence_range_step(values,type,std::int32_t{INT32_MIN},std::int32_t{INT32_MAX},1);
        std::shared_ptr<abc::Aggregate> callable;
        if (stored) {
            callable=std::make_shared<abc::Aggregate>(); callable->routine=0;
            for (std::size_t n=0;n<program.types.size();++n) if (program.types[n].kind==abc::CompoundKind::callable) callable->type=static_cast<abc::Type>(64+n);
        }
        const auto sequence=abc::sequence_transform(values,type,source,0,abc::SequenceTransform::skip_while,{},callable);
        const auto iterator=abc::sequence_begin(values,sequence);
        auto& cursor=*iterator->sequence->transform;
        cursor.iterator=abc::sequence_begin(values,source); cursor.prefix_done=true;
        cursor.positioned=true; cursor.available=true; cursor.index=0;
        cursor.source_index=std::uint64_t{INT32_MAX}+1;
        if (indexed) error([&]{(void)abc::sequence_resume(values,iterator,1,{});},"E_OVERFLOW");
        else require(abc::sequence_resume(values,iterator,1,{}) && std::get<std::int32_t>(abc::sequence_at(values,iterator,1,{}))==0,
            "Non-indexed SkipWhile can continue beyond integer index range");
        require(calls==0,"SkipWhile stops calling the predicate after the first false value");
    }

    result("function Below(n:integer):boolean; begin Result:=n<3; end; begin Writeln(Seq(1,2,3,1).TakeWhile(Below).ToArray); Writeln(Seq(1,2,3,1).SkipWhile(Below).ToArray); Writeln(PABCSystem.TakeWhile(Arr(1,2,4),Below).Count); end.","[1,2]\n[3,1]\n2\n");
    result("function Below(n,index:integer):boolean; begin Write(index); Result:=index<2; end; begin var t:=Seq(9,8,7,6).TakeWhile(Below); Write('C'); Writeln(' ',t.ToArray); Writeln(' ',t.ToArray); var s:=Seq(9,8,7,6).SkipWhile(Below); Writeln(' ',s.ToArray); Writeln(' ',s.ToArray); end.","C012 [9,8]\n012 [9,8]\n012 [7,6]\n012 [7,6]\n");
    result("function Prefix(n:integer):boolean; begin Write(n); if n>2 then Result:=(1 div 0)=0 else Result:=n<2; end; begin Writeln(' ',Seq(1,2,3,4).SkipWhile(Prefix).ToArray); end.","12 [2,3,4]\n");
    result("function Prefix(n:integer):boolean; begin Write(n); if n>2 then Result:=(1 div 0)=0 else Result:=n<2; end; begin Writeln(' ',Seq(1,2,3,4).TakeWhile(Prefix).ToArray); end.","12 [1]\n");
    result("function Yes(n:integer):boolean; begin Write('P'); Result:=True; end; begin Writeln(SeqFill(0,1).TakeWhile(Yes).Count,' ',SeqFill(0,1).SkipWhile(Yes).Count); Writeln(Seq(1,2).TakeWhile(Yes).ToArray); Writeln(Seq(1,2).SkipWhile(Yes).ToArray); end.","0 0\nPP[1,2]\nPP[]\n");
    result("function No(n:integer):boolean; begin Result:=False; end; begin Writeln(Seq(1,2).TakeWhile(No).Count,' ',Seq(1,2).SkipWhile(No).ToArray); end.","0 [1,2]\n");
    result("function Letter(c:char):boolean; begin Result:=c<>'!'; end; begin Writeln('ЯБ!В'.TakeWhile(Letter).ToArray); Writeln('ЯБ!В'.SkipWhile(Letter).ToArray); end.","[Я,Б]\n[!,В]\n");
    result("function UntilIndex(n,i:integer):boolean; begin Result:=i<2; end; begin var q:=Seq(1,2,3).TakeWhile(UntilIndex); foreach var a in q do foreach var b in q do Write(a,b,'|'); end.","11|12|21|22|");
    result("function Even(n:integer):boolean; begin Result:=n mod 2=0; end; function Two(n,i:integer):boolean; begin Result:=i<2; end; begin Writeln(Seq(1,2,3,4,5,6).Where(Even).TakeWhile(Two).ToArray); Writeln(Seq(1,2,3,4,5,6).Where(Even).SkipWhile(Two).ToArray); end.","[2,4]\n[6]\n");
    result("type R=record x:integer; a:array of integer; end; function Keep(r:R):boolean; begin r.x:=9; r.a[0]:=8; Result:=True; end; begin var r:R; r.x:=3; r.a:=Arr(7); var a:=Arr(r).TakeWhile(Keep).First; Writeln(a.x,' ',a.a[0],' ',r.x,' ',r.a[0]); end.","3 8 3 8\n");
    runtime_error("function Yes(n:integer):boolean; begin Result:=True; end; begin var s:sequence of integer; var q:=s.TakeWhile(Yes); Writeln('bad'); end.","E_NIL");
    runtime_error("function Yes(n:integer):boolean; begin Result:=True; end; begin var s:sequence of integer; var q:=s.SkipWhile(Yes); Writeln('bad'); end.","E_NIL");
    runtime_error("function Bad(n:integer):boolean; begin Result:=(1 div 0)=0; end; begin Seq(1).TakeWhile(Bad).Count; end.","E_DIV_ZERO");
    runtime_error("function Bad(n:integer):boolean; begin Result:=(1 div 0)=0; end; begin Seq(1).SkipWhile(Bad).Count; end.","E_DIV_ZERO");
    result("function Bad(n:integer):boolean; begin Result:=(1 div 0)=0; end; begin var q:=Seq(1).TakeWhile(Bad); var r:=Seq(1).SkipWhile(Bad); Writeln(q.Take(0).Count,' ',r.Take(0).Count); end.","0 0\n");
    for (const auto source:{"function F(n:integer):integer; begin Result:=n; end; begin Seq(1).TakeWhile(F); end.",
        "function F(n:real):boolean; begin Result:=True; end; begin Seq(1).SkipWhile(F); end.",
        "function F(var n:integer):boolean; begin Result:=True; end; begin Seq(1).TakeWhile(F); end.",
        "function F(n:integer;var i:integer):boolean; begin Result:=True; end; begin Seq(1).SkipWhile(F); end.",
        "begin Seq(1).TakeWhile; end.","begin Seq(1).SkipWhile(True); end."}) compile_error(source,"E_TYPE");
    auto invalid=abc::compile("function F(n:integer):integer; begin Result:=n; end; begin Seq(1).Select(F).Count; end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_select) instruction.op=abc::Op::sequence_takewhile;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("function F(n:integer):integer; begin Result:=n; end; begin Seq(1).Select(F).Count; end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_select) instruction.op=abc::Op::sequence_skipwhile;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
}

void sequence_zip_library() {
    result("begin Writeln(Zip(Seq(1,2,3),Seq(10,20)).ToArray); Writeln('ab'.Zip(Seq(1,2,3)).ToArray); end.","[(1,10),(2,20)]\n[(a,1),(b,2)]\n");
    result("begin Writeln(Zip(Seq(1),Seq('a'),Seq(2.5)).First); Writeln(Zip(Seq(1),Seq(2),Seq(3),Seq(4)).First); Writeln(Zip(Seq(1),Seq(2),Seq(3),Seq(4),Seq(5)).First); end.","(1,a,2.5)\n(1,2,3,4)\n(1,2,3,4,5)\n");
    result("function Add(a,b:integer):integer; begin Result:=a+b; end; function Sum3(a,b,c:integer):integer; begin Result:=a+b+c; end; function Sum4(a,b,c,d:integer):integer; begin Result:=a+b+c+d; end; function Sum5(a,b,c,d,e:integer):integer; begin Result:=a+b+c+d+e; end; begin Writeln(Zip(Seq(1,2),Seq(10,20),Add).ToArray); Writeln(Seq(1).Zip(Seq(2),Seq(3),Sum3).First); Writeln(Zip(Seq(1),Seq(2),Seq(3),Seq(4),Sum4).First); Writeln(Seq(1).Zip(Seq(2),Seq(3),Seq(4),Seq(5),Sum5).First); end.","[11,22]\n6\n10\n15\n");
    result("function Join(n:integer;c:char):string; begin Result:=IntToStr(n)+c; end; begin Writeln(PABCSystem.Zip(Arr(1,2),'ab',Join).ToArray); end.","[1a,2b]\n");
    result("function Source:sequence of integer; begin Write('S'); Result:=Seq(10,20); end; begin var z:=Zip(Seq(1,2),Source); Write('C'); Writeln(z.ToArray); Writeln(z.ToArray); end.","SC[(1,10),(2,20)]\n[(1,10),(2,20)]\n");
    result("function A(n:integer):integer; begin Write('A',n); Result:=n; end; function B(n:integer):integer; begin Write('B',n); Result:=n; end; begin var z:=Zip(Seq(1,2).Select(A),Seq(3).Select(B)); Write('C'); Writeln(' ',z.Count); end.","CA1B3A2 1\n");
    result("function F(a,b:integer):integer; begin Write('F'); Result:=a+b; end; begin var z:=Zip(Seq(1),Seq(2),F); Write('C'); Writeln(z.Count,' ',z.Count); end.","CFF1 1\n");
    result("begin var z:=Zip(Seq(1,2),Seq(3,4)); foreach var x in z do begin foreach var y in z do Write(x.Item1,y.Item2,'|'); end; end.","13|14|23|24|");
    result("begin Writeln(ZipTuple(Seq(1),Seq(2)).First); Writeln(Seq(1).ZipTuple(Seq(2),Seq(3)).First); Writeln(Seq(1).ZipTuple(Seq(2),Seq(3),Seq(4)).First); end.","(1,2)\n(1,2,3)\n(1,2,3,4)\n");
    result("type R=record x:integer; a:array of integer; end; begin var r:R; r.x:=3; r.a:=Arr(7); var rows:=Arr(r); var z:=Zip(rows,Seq(1)); var t:=z.First; rows[0].x:=9; rows[0].a[0]:=8; Writeln(t.Item1.x,' ',t.Item1.a[0],' ',z.First.Item1.x); end.","3 8 9\n");
    result("var data:array of integer; function Change(n:integer):integer; begin data[0]:=9; Result:=n; end; begin data:=Arr(1,2); var z:=Zip(data,Seq(10).Select(Change)); Writeln(z.First.Item1,' ',data[0]); end.","9 9\n");
    result("var data:List<integer>; function Change(n:integer):integer; begin data[0]:=9; Result:=n; end; begin data:=Arr(1,2).ToList; var z:=Zip(data,Seq(10).Select(Change)); Writeln(z.First.Item1,' ',data[0]); end.","1 9\n");
    runtime_error("var data:List<integer>; function Change(n:integer):integer; begin data[0]:=9; Result:=n; end; begin data:=Arr(1,2).ToList; var a:=Zip(data,Seq(10).Select(Change)).ToArray; end.","E_MODIFIED");
    runtime_error("var data:List<integer>; function Change(n:integer):integer; begin data.Add(9); Result:=n; end; begin data:=Arr(1).ToList; Zip(Seq(2).Select(Change),data).Count; end.","E_MODIFIED");
    result("begin var a:sequence of integer; var z:=Zip(a,Seq(1)); Writeln('created ',z.Take(0).Count); end.","created 0\n");
    runtime_error("begin var a:sequence of integer; Zip(a,Seq(1)).Count; end.","E_NIL");
    runtime_error("begin var a:sequence of integer; Zip(SeqFill(0,1),a).Count; end.","E_NIL");
    result("begin Writeln(Zip(SeqFill(0,1),Range(1,2,0)).Count); end.","0\n");
    runtime_error("begin Zip(Seq(1),Range(1,2,0)).Count; end.","E_RANGE");
    result("function Add(a,b:integer):integer; begin Result:=a+b; end; begin Writeln(Zip(Range(1,1000),Range(1001,2000),Add).Sum); Writeln(Zip('Я🌍',Seq(1,2,3,4)).Count); end.","2001000\n3\n");
    result("function F(a,b:integer):array of integer; begin Result:=new integer[2](a,b); end; begin var z:=Zip(Seq(1,2),Seq(3,4),F); Writeln(z.First,' ',z.Last); end.","[1,3] [2,4]\n");
    for (const auto source:{"begin Zip(Seq(1)); end.","begin Zip(Seq(1),Seq(2),Seq(3),Seq(4),Seq(5),Seq(6)); end.",
        "begin ZipTuple(Seq(1),Seq(2),Seq(3),Seq(4),Seq(5)); end.","begin Zip(1,Seq(2)); end.",
        "begin Zip(new integer[1,2],Seq(2)); end.","function F(a,b:real):real; begin Result:=a+b; end; begin Zip(Seq(1),Seq(2),F); end.",
        "procedure F(a,b:integer); begin end; begin Zip(Seq(1),Seq(2),F); end.",
        "function F(var a:integer;b:integer):integer; begin Result:=a+b; end; begin Zip(Seq(1),Seq(2),F); end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions limits; limits.call_limit=8;
    error([&]{(void)run("function F(a,b:integer):integer; begin Result:=a+b; end; begin var q:=Seq(1); for var i:=1 to 10 do q:=Zip(q,Seq(1),F); end.","",limits);},"E_LIMIT");
    limits={}; limits.cancelled=[] {return true;};
    error([&]{(void)run("begin Zip(Range(1,1000),Range(1,1000)).Count; end.","",limits);},"E_CANCELLED");
    auto invalid=abc::compile("begin Zip(Seq(1),Seq(2)).Count; end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_zip) instruction.operand=511;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("begin Zip(Seq(1),Seq(2)).Count; end.");
    for (auto& instruction:invalid.code) if (instruction.op==abc::Op::sequence_zip) instruction.operand=4U<<9;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
    invalid=abc::compile("function F(a,b:integer):integer; begin Result:=a+b; end; begin Zip(Seq(1),Seq(2),F).Count; end.");
    invalid.routines[0].parameters[0].by_reference=true;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
}

void constants_language() {
    result("const a=2; b=a*3+5; c:byte=b; d=1.3+2.4+2; e='a'#66; f:integer=Ord('Я'); begin Writeln(a,' ',b,' ',c,' ',d,' ',e,' ',f); var xs:=new integer[a](b,c); Writeln(xs); end.","2 11 11 5.7 aB 1071\n[11,11]\n");
    result("const a:int64=1; b:uint64=a+2; c:word=10*20; d=not(MaxInt); begin Writeln(b,' ',c,' ',d,' ',new integer[int64(1)+1](4,5)); end.","3 200 -2147483648 [4,5]\n");
    result("const c='x'; s:string=c; t:string=nil; yes=True; no=not yes; n=default(integer); begin Writeln(s,' ',t=nil,' ',no,' ',n); end.","x True False 0\n");
    result("const h=Round(1.3); h2=h; procedure P; const dh=h; begin Writeln(dh); end; begin P; P; Writeln(h2=h); end.","1\n1\nTrue\n");
    result("const n=3; procedure P; const n=2; a=n+1; begin Writeln(n,' ',a); end; begin P; Writeln(n); begin const n=5; Writeln(n); end; Writeln(n); end.","2 3\n3\n5\n3\n");
    result("procedure P; const n=ReadInteger; begin Writeln(n); end; begin P; P; Writeln(ReadInteger); end.","7\n7\n8\n","7 8");
    result("const a=ReadInteger; b=a+2; var x:=b; function F(n:integer:=a):integer; begin Result:=n; end; begin Writeln(a,' ',b,' ',x,' ',F); end.","5 7 7 5\n","5");
    result("function F:integer; const n=ReadInteger; begin Result:=n; end; var x:=F; begin Writeln(x,' ',F); end.","9 9\n","9");
    result("const a=1; procedure P(const a:integer); begin Writeln(a); end; begin P(3); var a:=4; Writeln(a); end.","3\n4\n");
    result("const a=1 shl 63; b=int64(1) shl 63; c=uint64(1) shl 63; d=byte(255); begin Writeln(a,' ',b,' ',c,' ',d); end.","-2147483648 -9223372036854775808 9223372036854775808 255\n");
    compile_error("const a=1; a=2; begin end.","E_DUPLICATE");
    compile_error("const a=missing; begin end.","E_NAME");
    compile_error("const a=b; b=1; begin end.","E_NAME");
    compile_error("var x:=1; const a=x; begin end.","E_TYPE");
    compile_error("function F:integer; begin Result:=1; end; const a=F; begin end.","E_TYPE");
    compile_error("procedure P(x:integer); const a=x; begin end; begin end.","E_TYPE");
    compile_error("const a:byte=256; begin end.","E_RANGE");
    compile_error("const a:integer='x'; begin end.","E_TYPE");
    compile_error("const a=MaxInt+1; begin end.","E_OVERFLOW");
    compile_error("const a=1 div 0; begin end.","E_DIV_ZERO");
    for (const auto source:{"const n=3; begin n:=4; end.","const n=3; begin Inc(n); end.",
        "const n=ReadInteger; begin n:=4; end.","const n=ReadInteger; begin Read(n); end.",
        "const n=3; begin for n:=1 to 3 do Write(n); end.","const n=ReadInteger; begin foreach n in Arr(1) do Write(n); end.",
        "const n=3; procedure P(var x:integer); begin end; begin P(n); end.",
        "const n=ReadInteger; procedure P(out x:integer); begin end; begin P(n); end.",
        "const s='abc'; begin SetLength(s,4); end."}) compile_error(source,"E_TYPE");
    runtime_error("const n=ReadInteger; begin end.","E_INPUT");
    runtime_error("const n=ISqrt(-1); begin end.","E_DOMAIN");
    result("const a=Arr(1,2); begin Writeln(a); end.","[1,2]\n");
    result("begin var n:byte:=100+1; Writeln(n); end.","101\n");
    result("begin Writeln(Seq(1,2).Skip(int64(1)).ToArray); end.","[2]\n");
    compile_error("begin var n:byte:=100+200; end.","E_RANGE");
}

void array_initializers_language() {
    result("begin var a:=new integer[3](4,5,6); Writeln(a,' ',a.Length,' ',a[1]); var empty:=new integer[0](); Writeln(empty=nil,' ',empty.Length); end.","[4,5,6] 3 5\nFalse 0\n");
    result("begin Writeln(new integer[1+2](1,2,3)); Writeln(new integer[(8 shr 1)-1](4,5,6)); Writeln(new integer[not(-2)](7)); Writeln(new integer[byte(2)](8,9)); end.","[1,2,3]\n[4,5,6]\n[7]\n[8,9]\n");
    result("begin var a:=new real[2](1,2.5); var b:=new string[3]('a',nil,'bc'); Writeln(a,' ',b,' ',b[1]=nil); var c:=new byte[2](0,255); Writeln(c); end.","[1,2.5] [a,nil,bc] True\n[0,255]\n");
    result("var trace:string; function F(n:integer):integer; begin trace:=trace+Chr(64+n); Result:=n; end; begin var a:=new integer[3](F(1),F(2),F(3)); Writeln(trace,' ',a); end.","ABC [1,2,3]\n");
    result("type R=record x:integer; a:array of integer; end; var r:R; function Change:R; begin r.x:=9; r.a[0]:=8; Result:=r; end; begin r.x:=3; r.a:=Arr(7); var a:=new R[2](r,Change); Writeln(a[0].x,' ',a[0].a[0],' ',a[1].x); end.","3 8 9\n");
    result("type Row=array of integer; begin var row:=Arr(1); var a:=new Row[2](row,row); a[0][0]:=7; Writeln(a[1][0],' ',a[0]=row); end.","7 True\n");
    result("type Pair=(integer,integer); begin var a:=new Pair[2]((1,2),(3,4)); Writeln(a[0].Item2,' ',a[1].Item1); end.","2 3\n");
    result("begin var m:=new integer[2,3]((1,2,3),(4,5,6)); Writeln(m.Rank,' ',m.GetLength(0),' ',m.GetLength(1),' ',m[1,2]); foreach var n in m do Write(n); end.","2 2 3 6\n123456");
    result("begin var a:=new integer[0,3](); var b:=new integer[2,0]((),()); Writeln(a.Length,' ',a.GetLength(1),' ',b.GetLength(0),' ',b.GetLength(1)); end.","0 3 2 0\n");
    result("var trace:string; function F(n:integer):integer; begin trace:=trace+Chr(64+n); Result:=n; end; begin var m:=new integer[2,2]((F(1),F(2)),(F(3),F(4))); Writeln(trace,' ',m[1,0]); end.","ABCD 3\n");
    result("function F(n:integer):array of integer; begin if n=0 then Result:=new integer[1](7) else Result:=new integer[2](n,F(n-1)[0]); end; begin Writeln(F(4)); end.","[4,3]\n");
    result("begin var m:=new integer[1,8]((1,2,3,4,5,6,7,8)); Writeln(m[0,7]); end.","8\n");
    compile_error("begin var a:=new integer[2](1); end.","E_TYPE");
    compile_error("begin var a:=new integer[0](1); end.","E_TYPE");
    compile_error("begin var a:=new integer[1](); end.","E_TYPE");
    compile_error("begin var a:=new integer[-1](); end.","E_RANGE");
    compile_error("begin var a:=new integer[2](1,'x'); end.","E_TYPE");
    compile_error("begin var a:=new integer[2,2]((1,2),(3)); end.","E_TYPE");
    compile_error("begin var a:=new integer[2,2]((1,2)); end.","E_TYPE");
    compile_error("begin var n:=2; var a:=new integer[n](1,2); end.","E_UNSUPPORTED");
    compile_error("function F:integer; begin Result:=2; end; begin var a:=new integer[F](1,2); end.","E_UNSUPPORTED");
    compile_error("begin var a:=new integer[1 div 0](); end.","E_DIV_ZERO");
    compile_error("begin var a:=new integer[MaxInt+1](); end.","E_OVERFLOW");
    runtime_error("begin var a:=new integer[2](1,1 div 0); end.","E_DIV_ZERO");
    const auto program=abc::compile("var trace:string; function F:integer; begin Write('called'); Result:=1; end; begin var a:=new integer[2](F,F); end.");
    abc::ExecutionOptions limits; limits.allocation_limit=4;
    std::istringstream input; std::ostringstream output;
    error([&]{abc::execute(program,input,output,limits);},"E_LIMIT");
    require(output.str().empty(),"Array allocation is checked before initializer callbacks");
}

void rectangular_arrays() {
    result("uses Arrays; begin var m:=new integer[1,2]; Arrays.FillByValue(m,3); var c:=PABCSystem.Copy(m); Writeln(PABCSystem.High(c),' ',c[0,1]); var a:=Arr(3,1,2); Arrays.Sort(a); Arrays.SortDescending(a); foreach var x in a do Write(x); end.","0 3\n321");
    compile_error("uses Arrays; begin var l:=new List<integer>; Arrays.Sort(l); end.","E_TYPE");
    result("uses Arrays; begin var m:=new integer[2,2]; m[0,0]:=1; m[0,1]:=20; m[1,0]:=-3; m[1,1]:=4; WriteMatrix(m,3); m.Write('|'); m.Writeln('/'); end.","  1  20 \n -3   4 \n1|20|\n-3|4|\n1/20/\n-3/4/\n\n");
    result("uses Arrays; begin var m:=new real[1,2]; m[0,0]:=1.5; m[0,1]:=2.25; WriteMatrix(m); Arrays.WriteMatrix(m,6,1); var a:=new real[1,1]; a[0,0]:=1.5; WriteMatrix(a,-6,-2); end.","1.50 2.25 \n   1.5    2.2 \n1.50   \n");
    result("uses Arrays; begin var m:=new string[1,2]; m[0,0]:=nil; m[0,1]:='Я'; WriteMatrix(m,4); var a:=new integer[3,0]; WriteMatrix(a,-1); a.Writeln; end."," nil    Я \n\n\n\n\n\n\n\n");
    result("begin Writeln('[',FormatValue(7,3),'] [',FormatValue(-7,1),'] [',FormatValue('🌍',4),']'); Writeln(FormatValue(MaxUInt64,2),' ',FormatValue(true,0)); Writeln(FormatValue(2.5,0,0),' ',FormatValue(3.5,0,0),' [',FormatValue(1.5,-6,-2),']'); end.","[  7] [-7] [  🌍]\n18446744073709551615 True\n2 4 [1.50  ]\n");
    result("uses Arrays; var m:array[,] of integer; var trace:string; function Width:integer; begin trace:=trace+'W'; SetLength(m,0,0); Result:=0; end; begin m:=new integer[1,2]; m[0,1]:=2; var old:=m; WriteMatrix(m,Width()); Writeln(trace,' ',m.Length,' ',old.Length); end.","0 2 \nW 0 2\n");
    result("uses Arrays; begin var m:=new real[0,2]; WriteMatrix(m,0,-2147483648); end.","");
    runtime_error("uses Arrays; begin var m:array[,] of integer; WriteMatrix(m); end.","E_NIL");
    runtime_error("uses Arrays; begin WriteMatrix(new integer[1,1],-1); end.","E_RANGE");
    runtime_error("begin FormatValue(1,-1); end.","E_RANGE");
    runtime_error("begin FormatValue(1.5,0,-2147483648); end.","E_OVERFLOW");
    runtime_error("begin FormatValue(1.5,0,2147483647); end.","E_LIMIT");
    compile_error("begin WriteMatrix(new integer[1,2]); end.","E_NAME");
    compile_error("uses Arrays; begin WriteMatrix(new integer[1,2],0,2); end.","E_TYPE");
    compile_error("uses Arrays; begin WriteMatrix(Arr(1,2)); end.","E_TYPE");
    abc::ExecutionOptions limits; std::size_t polls=0; limits.cancelled=[&]{return ++polls>20;};
    error([&]{(void)run("uses Arrays; begin WriteMatrix(new integer[20000,0]); end.","",limits);},"E_CANCELLED");
    auto invalid_output=abc::compile("uses Arrays; begin WriteMatrix(new integer[1,2]); end.");
    for (auto& instruction:invalid_output.code) if (instruction.op==abc::Op::write_matrix) instruction.operand=1;
    error([&]{abc::verify(invalid_output);},"E_BYTECODE");
    result("uses Arrays; begin SetRandomSeed(1); var a:=CreateRandomIntegerMatrix(2,3); foreach var x in a do Write(x,'|'); Writeln(' ',a.RowCount,' ',a.ColCount()); SetRandomSeed(1); var b:=Arrays.CreateRandomRealMatrix(1,2,5,7); Writeln(Round(b[0,0],2),' ',Round(b[0,1],2)); end.","25|11|47|77|66|43| 2 3\n0.5 0.22\n");
    result("uses Arrays; begin var a:=new integer[1,3]; SetRandomSeed(1); FillByRandom(a); foreach var x in a do Write(x,'|'); SetRandomSeed(1); a.FillRandom(10,12); Writeln(' ',a[0,0],' ',a[0,1],' ',a[0,2]); end.","25|11|47| 10 10 11\n");
    result("begin SetRandomSeed(1); var a:=MatrRandom(1,3); foreach var x in a do Write(x,'|'); Writeln; SetRandomSeed(1); var b:=PABCSystem.MatrRandomInteger(1,2,10,12); Writeln(b[0,0],' ',b[0,1]); end.","25|11|47|\n10 10\n");
    result("begin SetRandomSeed(1); var a:=MatrRandomReal(1,2,0,1); Writeln(a[0,0],' ',a[0,1]); var b:=MatrRandom; var c:=MatrRandomInteger(1); Writeln(RowCount(b),' ',ColCount(b),' ',c.RowCount,' ',c.ColCount); end.","0.25 0.11\n5 5 1 5\n");
    result("begin SetRandomSeed(1); var a:=MatrRandomReal(1,1,5); Writeln(a[0,0]); var b:=new real[1,2]; SetRandomSeed(1); b.FillRandom(5.0,7.0); Writeln(Round(b[0,0],2),' ',Round(b[0,1],2)); end.","6.24\n5.5 5.22\n");
    result("begin SetRandomSeed(1); var a:=MatrRandom(0,2,0,MaxInt); var b:=MatrRandomReal(1,0,0,1,16); Writeln(a.Length,' ',b.ColCount,' ',Random(100)); end.","0 0 24\n");
    result("begin var a:=new integer[1,2]; a[0,1]:=7; var b:=a.Copy; b[0,1]:=9; Writeln(a[0,1],' ',b.High,' ',b.ColCount); var c:=Arr(3,1,2); c.Sort; c.SortDescending(); foreach var x in c do Write(x); end.","7 0 2\n321");
    runtime_error("begin var m:=MatrRandom(-1,2); end.","E_RANGE");
    runtime_error("begin var m:=MatrRandom(1,1,0,MaxInt); end.","E_OVERFLOW");
    runtime_error("begin var m:=MatrRandomReal(1,1,0,1,16); end.","E_RANGE");
    compile_error("begin CreateRandomIntegerMatrix(1,2); end.","E_NAME");
    compile_error("uses Arrays; begin CreateRandomIntegerMatrix(1); end.","E_TYPE");
    compile_error("begin MatrRandom(1,2,3,4,5); end.","E_TYPE");
    result("begin var m:=new integer[2,3]; m[0,1]:=7; m[1,2]:=9; Writeln(m.Length,' ',m.Rank,' ',m.GetLength(0),' ',m.GetLength(1)); Writeln(m.GetLowerBound(0),' ',m.GetUpperBound(0),' ',m.GetUpperBound(1),' ',High(m)); foreach var x in m do Write(x,'|'); end.","6 2 2 3\n0 1 2 1\n0|7|0|0|0|9|");
    result("type Mat=array[,] of integer; begin var m:Mat; Writeln(Length(m),' ',Length(m,99),' ',High(m),' ',m=nil); SetLength(m,2,3); m[1,2]:=8; var old:=m; SetLength(m,3,2); Writeln(m.GetLength(0),' ',m.GetLength(1),' ',m[1,1],' ',old[1,2]); end.","0 0 -1 True\n3 2 0 8\n");
    result("begin var m:=new integer[2,2]; m[0,0]:=1; m[0,1]:=2; m[1,0]:=3; m[1,1]:=4; SetLength(m,3,3); foreach var x in m do Write(x); Writeln; SetLength(m,1,2); foreach var x in m do Write(x); end.","120340000\n12");
    result("begin var m:=new integer[1,1]; m[0,0]:=7; var old:=m; SetLength(m,1,1); Writeln(m=old,' ',m[0,0]); m[0,0]:=9; Writeln(old[0,0]); end.","False 7\n7\n");
    result("begin var a:=new integer[0,5]; var b:=new integer[3,0]; Writeln(a.Length,' ',a.GetUpperBound(0),' ',a.GetUpperBound(1)); Writeln(b.Length,' ',b.GetUpperBound(0),' ',b.GetUpperBound(1)); foreach var x in b do Write('bad'); end.","0 -1 4\n0 2 -1\n");
    result("type Mat=array[,] of integer; function Make:Mat; begin Result:=new integer[1,2]; Result[0,1]:=8; end; procedure Grow(var m:Mat); begin SetLength(m,2,3); end; begin var m:=Make; Grow(m); Writeln(m[0,1],' ',m.GetLength(1)); end.","8 3\n");
    result("type R=record x:integer; a:array of integer; end; begin var m:=new R[1,2]; m[0,0].x:=4; m[0,0].a:=Arr(7); var c:=Copy(m); c[0,0].x:=9; c[0,0].a[0]:=8; Writeln(m[0,0].x,' ',m[0,0].a[0],' ',c.Rank,' ',c.GetLength(1)); end.","4 8 2 2\n");
    result("begin var m:=new integer[2,2]; FillByValue(m,7); foreach var x in m do Write(x); var c:=Copy(m); c[0,0]:=8; Writeln(' ',m[0,0],' ',c[0,0]); end.","7777 7 8\n");
    result("begin var a:=new real[1,2]; a[0,1]:=1.5; var b:=new boolean[2,1]; b[1,0]:=true; Writeln(a[0,0],' ',a[0,1],' ',b[1,0]); var c:=new char[1,2]; c[0,0]:='Я'; Writeln(c[0,0],' ',Ord(c[0,1])); end.","0 1.5 True\nЯ 0\n");
    result("begin var a:=new integer[2]; Writeln(a.Rank,' ',a.GetLength(0),' ',a.GetUpperBound(0),' ',a.GetLowerBound(0)); Writeln(PABCSystem.Length(a,0)); end.","1 2 1 0\n2\n");
    result("type Mat=array[,] of integer; var m:Mat; var trace:string; function I:integer; begin trace:=trace+'I'; Result:=1; end; function J:integer; begin trace:=trace+'J'; Result:=0; end; begin m:=new integer[2,2]; m[I(),J()]:=7; Writeln(trace,' ',m[1,0]); end.","IJ 7\n");
    result("function R:integer; begin Write('R'); Result:=2; end; function C:integer; begin Write('C'); Result:=3; end; begin var m:=new integer[R(),C()]; Writeln(m.Length); end.","RC6\n");
    result("type Mat=array[,] of integer; var m:Mat; function Rows:integer; begin m:=new integer[1,1]; m[0,0]:=99; Result:=2; end; begin m:=new integer[1,1]; m[0,0]:=7; SetLength(m,Rows(),2); Writeln(m[0,0],' ',m.GetLength(0)); end.","7 2\n");
    result("type Mat=array[,] of integer; var a:array of Mat; var trace:string; function Index:integer; begin trace:=trace+'I'; Result:=0; end; begin a:=new Mat[1]; a[0]:=new integer[1,1]; a[0][0,0]:=7; SetLength(a[Index()],2,2); Writeln(trace,' ',a[0][0,0]); end.","II 7\n");
    result("begin var m:=new integer[2,2]; var old:=m; foreach var x in m do begin SetLength(m,1,1); Write(x); end; Writeln(' ',old.Length,' ',m.Length); end.","0000 4 1\n");
    for (const auto source:{"begin var a:array[,] of integer; Writeln(a.Length); end.","begin var a:array of integer; Writeln(a.Length); end.","begin var a:array[,] of integer; Writeln(a.Rank); end.","begin var a:array[,] of integer; Writeln(a.GetLength(0)); end.","begin var a:array[,] of integer; a[0,0]:=1; end."}) runtime_error(source,"E_NIL");
    for (const auto source:{"begin var a:=new integer[1,2]; Writeln(a[0,2]); end.","begin var a:=new integer[1,2]; a[-1,0]:=1; end.","begin var a:=new integer[3,0]; a[0,0]:=1; end.","begin var a:=new integer[1,2]; Writeln(a.GetLength(2)); end.","begin var a:=new integer[2]; Writeln(a.GetUpperBound(-1)); end."}) runtime_error(source,"E_BOUNDS");
    for (const auto source:{"begin var n:integer:=-1; var a:=new integer[n,2]; end.","begin var a:=new integer[1,1]; var n:integer:=-1; SetLength(a,n,2); end."}) runtime_error(source,"E_RANGE");
    runtime_error("begin var a:=new integer[2147483647,2147483647]; end.","E_LIMIT");
    for (const auto source:{"begin var a:=new integer[2,2]; Writeln(a[0]); end.","begin var a:=new integer[2]; Writeln(a[0,0]); end.","begin var a:=new integer[2,2]; SetLength(a,2); end.","begin var a:=new integer[2]; SetLength(a,2,3); end.","begin var a:=new integer[1,2]; Sort(a); end.","begin var a:=new integer[1,2]; Reverse(a); end.","begin var a:=new integer[1,2]; var b:array of integer:=a; end.","begin var a:=new integer[1,2]; Writeln(a.GetLength(1.5)); end."}) compile_error(source,"E_TYPE");
    compile_error("begin var a:array[,,] of integer; end.","E_UNSUPPORTED");
    compile_error("begin var a:=new integer[1,2,3]; end.","E_UNSUPPORTED");
    auto program=abc::compile("begin var a:=new integer[1,2]; Writeln(a[0,1]); end.");
    program.types[0].rank=3; error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin var a:=new integer[1,2]; Writeln(a[0,1]); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::get_index) instruction.operand=1;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin var a:=new integer[1,2]; Writeln(a.Rank); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::array_query) instruction.operand=999;
    error([&]{abc::verify(program);},"E_BYTECODE");
}

void console_unicode_output() {
    result("begin foreach var c in '🌍' do Write(c); end.","🌍");
    result("begin Write(#55356); Write(#57101); end.","🌍");
    result("begin Writeln(#55356,#57101); end.","🌍\n");
    result("begin Write(#55356); Write(''); Write(#57101); end.","🌍");
    result("begin Write(#57101); end.","�");
    result("begin Write(#55356); end.","�");
    result("begin Write(#55356); Exit; Write(#57101); end.","�");
    result("begin Write(#55356); Write(#55356); Write(#57101); end.","�🌍");
    result("begin Write(#55356); Write(1); Write(#57101); end.","�1�");
    result("begin var s:='🌍'; Write(Copy(s,1,1)); Write(Copy(s,2,1)); end.","🌍");
    result("uses Arrays; begin WritelnArray(Arr(#55356,#57101),''); WritelnArray(Arr(#55356,#57101)); end.","🌍\n� �\n");
    result("uses Collections; begin var q:=new Queue<char>; q.Enqueue(#57101); Write(#55356); q.Print; end.","🌍 ");
    result("uses Collections; begin var l:=new LinkedList<char>; l.AddLast(#57101); Write(#55356); l.Print; end.","🌍 ");
    result("begin Write(#55356); var n:=ReadInteger(#57101); Writeln(n); end.","🌍 7\n","7\n");
    result("begin Write(#0); end.",std::string(1,'\0'));
    abc::ExecutionOptions options; options.output_limit=4;
    require(run("begin Write(#55356); Write(#57101); end.","",options)=="🌍","UTF-8 output limit counts paired surrogate bytes once");
    options.output_limit=3;
    error([&]{(void)run("begin Write(#55356); Write(#57101); end.","",options);},"E_LIMIT");
    options.output_limit=2;
    error([&]{(void)run("begin Write(#55356); end.","",options);},"E_LIMIT");
    std::istringstream input; std::ostringstream output;
    error([&]{abc::execute(abc::compile("begin Write(#55356); Writeln(1 div 0); end."),input,output);},"E_DIV_ZERO");
    require(output.str()=="�","Pending console surrogate is flushed without replacing the execution error");
    struct BrokenBuffer:std::streambuf {
        std::streamsize xsputn(const char*,std::streamsize) override {return 0;}
        int sync() override {return -1;}
    } buffer;
    std::ostream broken(&buffer); broken.exceptions(std::ios::badbit|std::ios::failbit);
    error([&]{abc::execute(abc::compile("begin Writeln('x'); end."),input,broken);},"E_OUTPUT");
    std::istringstream final_token("7"); final_token.exceptions(std::ios::badbit|std::ios::failbit|std::ios::eofbit);
    std::ostringstream token_output;
    abc::execute(abc::compile("begin Writeln(ReadInteger); end."),final_token,token_output);
    require(token_output.str()=="7\n","A final token survives EOF exceptions enabled by the C++ host");
    std::istringstream ended; ended.exceptions(std::ios::badbit|std::ios::failbit|std::ios::eofbit);
    std::ostringstream eof_output;
    abc::execute(abc::compile("begin Writeln(Ord(ReadChar)); end."),ended,eof_output);
    require(eof_output.str()=="65535\n","EOF character survives host stream exception flags");
    struct BrokenInput:std::streambuf {
        int_type underflow() override {throw std::ios_base::failure("broken input");}
    } input_buffer;
    std::istream failed(&input_buffer); failed.exceptions(std::ios::badbit);
    error([&]{abc::execute(abc::compile("begin ReadInteger; end."),failed,eof_output);},"E_INPUT");
}

void native_type_names() {
    const auto fixtures=std::filesystem::path(abc::from_utf8(__FILE__)).parent_path()/"fixtures";
    std::ifstream corpus(fixtures/"type-names-reference.tsv");require(static_cast<bool>(corpus),"Independent type-name reference corpus is present");
    const std::string prelude="uses Collections;type MiXeDRecord=record X:integer;end;MiXeDClass=class end;Цвет=(Красный,Синий);RefArray=function(var a:array of integer;var b:List<string>):real;RefShapes=procedure(var a:set of integer;var b:(integer,string);var c:Func<integer,string>;var d:array of List<integer>);";
    std::string row;std::size_t rows=0;
    while(std::getline(corpus,row)){
        if(!row.empty() && row.back()=='\r')row.pop_back();const auto tab=row.find('\t');
        if(tab==std::string::npos){require(false,"Malformed type-name reference row");continue;}
        result(prelude+"begin Writeln(TypeToTypeName("+row.substr(0,tab)+"));end.",row.substr(tab+1)+"\n");++rows;
    }
    require(rows==47,"Every independent type-name reference outcome loaded");
    for(const auto& [type,name]:{std::pair<std::string,std::string>{"integer","integer"},{"int64","int64"},{"real","real"},{"boolean","boolean"},{"char","char"},{"byte","byte"},{"shortint","shortint"},{"word","word"},{"smallint","smallint"},{"longword","longword"},{"uint64","uint64"},{"BigInteger","BigInteger"},{"Text","Text"},{"System.Type","Type"},{"System.Void","Void"}})
        result("begin Writeln(TypeToTypeName(typeof("+type+")));end.",name+"\n");
    result("begin Writeln(TypeName(1),' ',TypeName(1.5),' ',TypeName(True),' ',TypeName('xy'),' ',TypeName(#65));end.","integer real boolean string char\n");
    result("begin Writeln(TypeName(nil),' ',TypeToTypeName(nil));var t:System.Type;Writeln(t=nil,' ',TypeToTypeName(t),' ',TypeName(t));end.","nil nil\nTrue nil nil\n");
    result("begin var t:System.Type:=typeof(integer);Writeln(t=typeof(integer),' ',t<>typeof(int64),' ',TypeToTypeName(t));Writeln(TypeName(t),' ',TypeToTypeName(t.GetType),' ',TypeToTypeName(typeof(System.Type)));end.","True True integer\nRuntimeType RuntimeType Type\n");
    result("type MyRecord=record n:integer;end;Alias=MyRecord;MyClass=class end;МойТип=(Один,Два);begin Writeln(TypeName(default(MyRecord)),' ',TypeToTypeName(typeof(Alias)),' ',TypeName(new MyClass),' ',TypeName(Один));end.","MyRecord MyRecord MyClass МойТип\n");
    result("type Box=class t:System.Type;end;begin var a:=new System.Type[2];a[0]:=typeof(integer);var b:=new Box;b.t:=a[0];Writeln(a[1]=nil,' ',b.t=typeof(integer));a.Fill(nil);Writeln(a[0]=nil,' ',a[1]=nil);end.","True True\nTrue True\n");
    result("begin Writeln(TypeToTypeName(typeof(array of array[,] of integer)));Writeln(TypeToTypeName(typeof(List<(integer,string)>)));Writeln(TypeToTypeName(typeof(set of char)));Writeln(TypeName((1,'xy')));end.","array of array[,] of integer\nList<(integer, string)>\nset of char\n(integer, string)\n");
    result("type F=function(var n:integer;s:string):real;P=procedure(var a:array of integer);begin Writeln(TypeToTypeName(typeof(F)));Writeln(TypeToTypeName(typeof(P)));Writeln(TypeToTypeName(typeof(Func0<integer>)),' ',TypeToTypeName(typeof(Action0)));end.","function(Int32&, string): real\nprocedure(Int32[]&)\nfunction: integer procedure\n");
    result("uses Collections;begin Writeln(TypeToTypeName(typeof(Stack<integer>)),' ',TypeToTypeName(typeof(Queue<string>)));Writeln(TypeToTypeName(typeof(AssocArray<string,integer>)));var h:=new HashSet<System.Type>;Writeln(h.Add(typeof(integer)),' ',h.Add(typeof(integer)),' ',h.Contains(typeof(integer)));end.","Stack<integer> Queue<string>\nAssocArray<string, integer>\nTrue False True\n");
    result("begin Writeln(TypeName(Seq(1,2)),' ',TypeToTypeName(typeof(sequence of integer)));Writeln(TypeName(Seq(1,2).Select(n->n+1)));var l:=new List<integer>;Writeln(TypeName(l.AsEnumerable));end.","array of integer IEnumerable<integer>\nsequence of integer\nList<integer>\n");
    result("begin Writeln(TypeName(SeqRandomInteger(1,0,MaxInt)));Writeln(TypeName(SeqRandomReal(1,0.0,1.0,99)));end.","sequence of integer\nsequence of real\n");
    result("begin Writeln(TypeName(Encoding.UTF8),' ',TypeName(Encoding.Unicode),' ',TypeName(Encoding.ASCII));Writeln(TypeToTypeName(typeof(System.Text.Encoding)));end.","UTF8Encoding UnicodeEncoding ASCIIEncoding\nEncoding\n");
    result("var calls:integer;function Value:integer;begin Inc(calls);Result:=7;end;begin Writeln(TypeName(Value),' ',calls);Writeln(TypeToTypeName(Value().GetType),' ',calls);end.","integer 1\ninteger 2\n");
    result("function TypeName(n:integer):string:='local';begin Writeln(TypeName(1),' ',PABCSystem.TypeName(1));var names:=Arr(typeof(integer),typeof(string)).Select(TypeToTypeName).ToArray;Writeln(names);end.","local integer\n[integer,string]\n");
    result("type C=class function GetType:integer:=7;end;begin Writeln(new C.GetType);end.","7\n");
    for(const auto& source:{"begin var s:string:=nil;s.GetType;end.","begin var a:array of integer:=nil;a.GetType();end.","begin var t:System.Type;t.GetType;end."})runtime_error(source,"E_NIL");
    for(const auto& source:{"begin Write('must never run');TypeToTypeName(1);end.","begin TypeName;end.","begin TypeName(1,2);end.","begin 1.GetType(2);end."})compile_error(source,"E_TYPE");
    std::string type="integer",expected="integer";for(int i=0;i<32;++i){type="array of "+type;expected="array of "+expected;}
    result("begin Writeln(TypeToTypeName(typeof("+type+")));end.",expected+"\n");
    compile_error("begin TypeToTypeName(typeof(array of "+type+"));end.","E_BYTECODE");
    auto program=abc::compile("begin Writeln(TypeToTypeName(typeof(integer)));TypeName(1);1.GetType;end.");
    for(int kind=0;kind<4;++kind){auto bad=program;
        if(kind<2){for(auto& value:bad.constants)if(auto* descriptor=std::get_if<abc::ReflectedType>(&value)){if(kind==0)descriptor->target=static_cast<abc::Type>(9999);else descriptor->implementation=1;break;}}
        else for(auto& op:bad.code)if(op.op==abc::Op::type_operation){if(kind==2)op.operand=99;else op.type=abc::Type::unit;break;}
        error([&]{abc::verify(bad);},"E_BYTECODE");
    }
    auto invalid_variant=abc::compile("begin TypeToTypeName(typeof(sequence of integer));end.");
    for(auto& value:invalid_variant.constants)if(auto* descriptor=std::get_if<abc::ReflectedType>(&value))descriptor->implementation=32U+static_cast<unsigned>(abc::SequenceProvider::transform)*16U+15U;
    error([&]{abc::verify(invalid_variant);},"E_BYTECODE");
    abc::ExecutionOptions limited;limited.instruction_limit=2;error([&]{(void)abc::reflected_type_name(program,{abc::Type::integer},{},limited);},"E_LIMIT");
    limited={};limited.cancelled=[]{return true;};error([&]{(void)abc::reflected_type_name(program,{abc::Type::integer},{},limited);},"E_CANCELLED");
    abc::Program cyclic;cyclic.types.push_back({"array",abc::CompoundKind::array,abc::Type::first_compound,{}});limited={};limited.instruction_limit=100;
    error([&]{(void)abc::reflected_type_name(cyclic,{abc::Type::first_compound},{},limited);},"E_LIMIT");
    const auto p=abc::compile("begin\nvar s:string:=nil;s.GetType;end.");std::istringstream in;std::ostringstream out;
    try{abc::execute(p,in,out);require(false,"Expected nil type receiver");}catch(const abc::Error& e){require(e.code=="E_NIL" && e.location.line==2 && !e.russian.empty(),"GetType nil errors retain source position and both languages");}
}

void builtin_callable_library() {
    std::size_t public_signatures=0;
    for(const auto& signature:abc::stdlib::signatures()){
        if(signature.name.starts_with("$"))continue;
        const auto unit=signature.unit.empty() ? std::string("PABCSystem") : std::string(signature.unit);
        std::string source=signature.unit.empty() ? "" : "uses "+unit+";";
        source+="type CallbackType=";source+=signature.result==abc::Type::unit ? "procedure(" : "function(";
        for(std::size_t n=0;n<signature.parameters.size();++n){
            if(n)source+=";";
            if(signature.reference_index==n)source+="var ";
            source+="a"+std::to_string(n)+":"+std::string(abc::type_name(signature.parameters[n]));
        }
        source+=")";if(signature.result!=abc::Type::unit)source+=":"+std::string(abc::type_name(signature.result));
        source+=";begin var callback:CallbackType:="+unit+"."+std::string(signature.name)+";end.";
        result(source,"");++public_signatures;
    }
    if(trace_tests())std::cerr<<"PUBLIC CALLABLE SIGNATURES "<<public_signatures<<'\n';
    require(public_signatures>200,"Every public closed catalog signature binds as a typed value without invoking its body");
    result("begin Writeln(Seq(-1,2).Select(Abs).ToArray);end.","[1,2]\n");
    result("begin var f:Func<integer,integer>:=Abs;var g:Func<integer,int64>:=Sqr;Writeln(f(-7),' ',g(50000));end.","7 2500000000\n");
    result("var f:Func<real,real>:=Sin;begin Writeln(f(0));end.","0\n");
    result("begin var p:function(x:real;n:integer):real:=Power;Writeln(p(2,5));end.","32\n");
    result("begin var reader:Func0<integer>:=ReadInteger;Writeln(reader(),' ',reader());end.","10 20\n","10 20");
    result("begin var count:Func0<integer>:=ParamCount;var n:=ParamCount;Writeln(count(),' ',n);end.","0 0\n");
    result("begin var f:=Sqrt;Writeln(f(9));end.","3\n");
    result("begin var f:Func<string,string>:=UpperCase;Writeln(f('Яа'));Writeln(Seq('one','два').Select(UpperCase).ToArray);end.","ЯА\n[ONE,ДВА]\n");
    result("begin var a:array of int64:=Seq(2,3).Select(Sqr).ToArray;Writeln(a);Writeln('1a2'.Where(IsDigit).ToArray);end.","[4,9]\n[1,2]\n");
    result("function Make:Func<integer,integer>:=Abs;type Holder=record f:Func<integer,integer>;end;begin var h:Holder;h.f:=Make;var a:=Arr(h.f,Make);Writeln(a[0](-5),' ',a[1](-6));end.","5 6\n");
    result("function Abs(n:integer):integer:=99;begin var local:Func<integer,integer>:=Abs;var native:Func<integer,integer>:=PABCSystem.Abs;Writeln(local(-2),' ',native(-2));end.","99 2\n");
    result("begin var draw:Func<integer,integer>:=Random;Randomize(37);var n:=draw(100);Randomize(37);Writeln(n=Random(100));end.","True\n");
    result("uses School;begin var f:Func<int64,string>:=School.Bin;var g:Func<int64,string>:=Bin;Writeln(f(5),' ',g(3));end.","101 11\n");
    for(const auto& source:{"begin var f:=Abs;end.","begin Seq(1,2).Select(Random).Count;end.","begin var f:Func<integer,real>:=Abs;end.","begin var f:procedure(var n:integer):=Sleep;end.","begin var f:Func0<integer>:=Random;end."})compile_error(source,"E_TYPE");
    compile_error("begin Write('must never run');var f:Func<string,string>:=ReadFileToEnd;end.","E_NAME");
    const auto directory=std::filesystem::temp_directory_path()/("abc-native-callable-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directory(directory);struct Cleanup{std::filesystem::path path;~Cleanup(){std::error_code ec;std::filesystem::remove_all(path,ec);}} cleanup{directory};
    const auto file=directory/"typed.txt";std::string literal="'";for(char c:abc::to_utf8(file.u16string())){literal+=c;if(c=='\'')literal+=c;}literal+="'";
    result("uses FilesOperations;begin DefaultEncoding:=Encoding.UTF8;var put:procedure(path:string;text:string):=FilesOperations.WriteStringToFile;var get:Func<string,string>:=ReadFileToEnd;put("+literal+",'Я🌍');Writeln(get("+literal+")='Я🌍'+NewLine);end.","True\n");
    result("begin var open:Func<string,Text>:=OpenRead;var closeFile:Action<Text>:=PABCSystem.CloseFile;var f:=open("+literal+");Writeln(f.ReadToEnd);closeFile(f);Writeln(DeleteFile("+literal+"));end.","Я🌍\nTrue\n");
}

void termination_library() {
    const auto stopped=[](std::string_view source,std::int32_t expected,std::string_view expected_output){
        if(trace_tests())std::cerr<<"HALT "<<source.substr(0,160)<<'\n';
        try{std::istringstream in;std::ostringstream out;const auto code=abc::execute(abc::compile(source),in,out);
            require(code==expected && out.str()==expected_output,"Halt returns its execution code and stops all remaining language work");
        }catch(const std::exception& e){require(false,std::string(source)+" -> "+e.what());}
    };
    stopped("begin Write('before');Halt;Write('after');end.",0,"before");
    stopped("begin PABCSystem.Halt();Write('after');end.",0,"");
    for(const auto code:{INT32_MIN,-1,0,7,255,INT32_MAX})stopped("begin Write('before');Halt("+std::to_string(code)+");Write('after');end.",code,"before");
    stopped("procedure Stop;begin Halt(9);Write('after stop');end;procedure Outer;begin Stop;Write('after outer');end;begin Write('before');Outer;Write('after main');end.",9,"before");
    stopped("function Code:integer;begin Write('arg');Result:=7;end;begin Halt(Code);Write('after');end.",7,"arg");
    stopped("procedure Stop(n:integer);begin Write(n);if n=2 then Halt(8);end;begin Arr(1,2,3).ForEach(Stop);Write('after');end.",8,"12");
    stopped("function Map(n:integer):integer;begin Write(n);if n=2 then Halt(11);Result:=n;end;begin Seq(1,2,3).Select(Map).Count;Write('after');end.",11,"12");
    stopped("begin var stop:Action<integer>:=Halt;stop(19);Write('after');end.",19,"");
    stopped("begin var stop:Action0:=Halt;stop();Write('after');end.",0,"");
    stopped("begin var stop:Action<integer>:=PABCSystem.Halt;stop(17);Write('after');end.",17,"");
    stopped("begin Arr(4,5).ForEach(Halt);Write('after');end.",4,"");
    stopped("procedure Halt;begin Write('local');end;begin Halt;PABCSystem.Halt(3);Write('after');end.",3,"local");
    stopped("begin Write(#55356);Halt(6);end.",6,"�");
    stopped("begin Write('ordinary');end.",0,"ordinary");
    result("begin Write('next execution');end.","next execution");
    for(const auto& source:{"begin Write('must never run');Halt(True);end.","begin Write('must never run');Halt('x');end.","begin Halt(1,2);end.","begin var stop:Action<real>:=Halt;end.","begin var stop:procedure(var n:integer):=Halt;end.","begin Halt;var n:integer:='bad';end."})compile_error(source,"E_TYPE");
    abc::ExecutionOptions options;options.output_limit=2;error([&]{(void)run("begin Write(#55356);Halt;end.","",options);},"E_LIMIT");
    const auto directory=std::filesystem::temp_directory_path()/("abc-native-halt-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directory(directory);struct Cleanup{std::filesystem::path path;~Cleanup(){std::error_code ec;std::filesystem::remove_all(path,ec);}} cleanup{directory};
    const auto file=directory/"buffered.txt";std::string literal="'";for(char c:abc::to_utf8(file.u16string())){literal+=c;if(c=='\'')literal+=c;}literal+="'";
    stopped("begin var f:=OpenWrite("+literal+",Encoding.UTF8);f.Write('buffered');Halt(5);end.",5,"");
    require(abc::read_text_file(abc::FileContext{},file.u16string(),{})==u"buffered","Halt unwinds native file owners and flushes buffered output");
    stopped("function Stop(s:string):boolean;begin Halt(4);Result:=True;end;begin var f:=OpenRead("+literal+");f.Lines.Where(Stop).Count;Write('after');end.",4,"");
    require(abc::delete_file(abc::FileContext{},file.u16string()),"Halt inside a lazy reader callback releases every file handle");
}

void system_environment_library() {
    abc::ExecutionOptions options;options.executable_name=u"D:\\native\\app.exe";options.arguments={u"first",u"",u"два слова",u"🌍"};
    result("begin Writeln(ParamCount,' ',PABCSystem.ParamCount());for var i:=1 to ParamCount do Writeln('[',ParamStr(i),']');Writeln(ParamStr(0),' ',GetEXEFileName);Writeln(PascalABCVersion);end.",
        "4 4\n[first]\n[]\n[два слова]\n[🌍]\nD:\\native\\app.exe D:\\native\\app.exe\n3.2.0.1364\n","",options);
    for(const auto& marker:{u"[REDIRECTIOMODE]",u"[RUNMODE]"}){
        auto redirected=options;redirected.arguments={marker,u"one",u"two"};
        result("begin Writeln(ParamCount,' ',ParamStr(0));Writeln(ParamStr(-1)=GetEXEFileName,' ',ParamStr(1),' ',ParamStr(2));end.",
            "2 "+abc::to_utf8(marker)+"\nTrue one two\n","",redirected);
        error([&]{(void)run("begin ParamStr(3);end.","",redirected);},"E_BOUNDS");
    }
    auto ordinary=options;ordinary.arguments={u"[runmode]",u"one"};result("begin Writeln(ParamCount,' ',ParamStr(0)=GetEXEFileName,' ',ParamStr(1));end.","2 True [runmode]\n","",ordinary);
    for(const auto& index:{"-2147483648","-1","5","2147483647"})error([&]{(void)run("begin ParamStr("+std::string(index)+");end.","",options);},"E_BOUNDS");
    result("begin Writeln(ParamCount,' ',ParamStr(0)=GetEXEFileName,' ',FileExists(GetEXEFileName));end.","0 True True\n");
    result("function ParamCount:integer:=7;begin Writeln(ParamCount,' ',PABCSystem.ParamCount,' ',PABCSystem.ParamStr(1));end.","7 4 first\n","",options);
    result("function Value:integer:=ParamCount;begin var f:()->string:=()->ParamStr(3);Writeln(Value,' ',f());end.","4 два слова\n","",options);
    for(const auto& source:{"begin ParamCount(1);end.","begin ParamStr('x');end.","begin GetEXEFileName(1);end.","begin PascalABCVersion(1);end.","begin DiskFree(True);end.","begin DiskSize(1.5);end.","begin var n:integer:=DiskSize('C:');end."})compile_error(source,"E_TYPE");
    auto argument_limit=options;argument_limit.arguments={std::u16string(1'048'577,u'x')};error([&]{(void)run("begin ParamStr(1);end.","",argument_limit);},"E_LIMIT");
    abc::ProgramEnvironment direct(options);require(direct.executable({})==options.executable_name && direct.parameter(2,{}).empty(),"Native environment retains image identity and empty string arguments");
    const auto source=abc::compile("begin\nParamStr(9);\nend.");std::istringstream input;std::ostringstream output;
    try{abc::execute(source,input,output,options);require(false,"Expected command-line index failure");}catch(const abc::Error& e){require(e.code=="E_BOUNDS" && e.location.line==2 && !e.russian.empty(),"Command-line index diagnostics retain source position and both languages");}
    for(const auto& [number,expected]:{std::pair<std::int32_t,std::u16string>{INT32_MIN,u"A:"},{-1,u"A:"},{1,u"A:"},{2,u"B:"},{26,u"Z:"},{27,u"Z:"},{INT32_MAX,u"Z:"}})
        require(abc::disk_name_from_number(number,u"/native/abc")==expected,"Numbered disks clamp to the source A..Z range");
    require(abc::disk_name_from_number(0,u"D:\\tools\\app.exe")==u"D:" && abc::disk_name_from_number(0,u"/native/abc")==u"C:" && abc::disk_name_from_number(0,u"[RUNMODE]")==u"C:","Disk zero uses ParamStr zero's first colon and the source C fallback");
    result("begin Writeln(DiskFree(nil),' ',DiskSize(nil),' ',DiskFree(''),' ',DiskSize(''));end.","-1 -1 -1 -1\n");
    result("begin Writeln(DiskSize(-2147483648)=DiskSize('A:'),' ',DiskSize(2147483647)=DiskSize('Z:'),' ',DiskSize(0)=DiskSize('D:'));end.","True True True\n","",options);
    {
        const auto total=abc::disk_space(abc::FileContext{},std::u16string(
#ifdef _WIN32
            u"C:"
#else
            u"/"
#endif
        ),true,{},{});require(total>=0,"Native disk capacity query succeeds for a real local volume");
    }
    const auto root=std::filesystem::temp_directory_path()/("abc-native-disk-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directory(root);struct Cleanup{std::filesystem::path path;~Cleanup(){std::error_code ec;std::filesystem::remove_all(path,ec);}} cleanup{root};
    abc::FileContext files;files.change_directory(root.u16string(),{});
#ifdef _WIN32
    const auto drive=root.root_name().u16string();const auto expected=abc::disk_space(files,drive,true,{},{});
    require(expected>=0 && abc::disk_space(files,drive+u"\\missing-directory\\file",true,{},{})==expected,"Windows DriveInfo ignores the path tail after the drive root");
    require(abc::disk_space(files,drive+std::u16string(1,char16_t{})+u"ignored",true,{},{})==expected,"Windows DriveInfo ignores embedded NUL after its parsed root");
    require(abc::disk_space(files,std::u16string(u"\\\\server\\share"),true,{},{})==-1,"Windows DriveInfo rejects UNC drive names");
#else
    std::filesystem::create_directory(root/"C:");
    require(abc::disk_space(files,std::u16string(u"C:"),true,{},{})==abc::disk_space(files,root.u16string(),true,{},{}),"Unix DriveInfo accepts a relative directory with a colon");
    std::ofstream(root/"plain")<<"x";require(abc::disk_space(files,std::u16string(u"plain"),true,{},{})>=0,"Unix DriveInfo queries space for regular files too");
    require(abc::disk_space(files,std::u16string(u"missing"),true,{},{})==-1,"Missing Unix drive names return source failure sentinel");
#ifdef __linux__
    std::error_code link_error;std::filesystem::create_directory_symlink("/proc",root/"link",link_error);
    if(!link_error)require(abc::disk_space(files,std::u16string(u"link/../proc"),true,{},{})==abc::disk_space(files,std::u16string(u"/proc"),true,{},{}),"Unix disk queries retain filesystem symlink/parent resolution rather than lexical folding");
#endif
#endif
    const auto free=abc::disk_space(files,root.u16string(),false,{},{}),size=abc::disk_space(files,root.u16string(),true,{},{});
    require(free>=0 && size>=free,"DiskFree reports total free bytes bounded by capacity");
    auto cancelled=options;cancelled.cancelled=[] {return true;};error([&]{(void)abc::disk_space(files,std::u16string(u"C:"),false,{},cancelled);},"E_CANCELLED");
}

void file_name_library() {
    auto temporary=std::filesystem::temp_directory_path();while(temporary.filename().empty() && temporary.parent_path()!=temporary)temporary=temporary.parent_path();
    const auto parent=temporary/("abc-native-file-names-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())),root=parent/"Root";
    std::filesystem::create_directories(root);
    struct Cleanup{std::filesystem::path path;~Cleanup(){std::error_code ec;std::filesystem::remove_all(path,ec);}} cleanup{parent};
    abc::FileContext files;files.change_directory(root.u16string(),{});
    // ChDir resolves Unix symlinks and Windows short directory aliases.
    const std::filesystem::path resolved_root(files.directory({}));
    const auto resolved_parent=resolved_root.parent_path(),resolved_temporary=resolved_parent.parent_path();
    const auto path_literal=[](const std::filesystem::path& path){const auto text=abc::to_utf8(path.u16string());std::string result="'";for(char c:text){result+=c;if(c=='\'')result+=c;}return result+"'";};
#ifdef _WIN32
    const auto fixtures=std::filesystem::path(abc::from_utf8(__FILE__)).parent_path()/"fixtures";
    std::ifstream corpus(fixtures/"file-names-windows.tsv");require(static_cast<bool>(corpus),"Independent FileInfo filename corpus is present");
    const auto decode=[](std::string_view text){const auto nibble=[](char c){return c<='9' ? c-'0' : c-'A'+10;};std::u16string result;for(std::size_t i=0;i+3<text.size();i+=4)result+=static_cast<char16_t>(nibble(text[i])*16+nibble(text[i+1])+(nibble(text[i+2])*16+nibble(text[i+3]))*256);return result;};
    const auto substitute=[&](std::u16string text){
        for(const auto& [from,to]:{std::pair<std::u16string,std::u16string>{u"{root}",resolved_root.u16string()},{u"{parent}",resolved_parent.u16string()},{u"{temp}",resolved_temporary.u16string()},{u"{drive}",resolved_root.root_name().u16string()}}){for(auto at=text.find(from);at!=std::u16string::npos;at=text.find(from,at+to.size()))text.replace(at,from.size(),to);}
        auto drive=resolved_root.root_name().u16string();if(!drive.empty() && drive[0]>=u'A' && drive[0]<=u'Z')drive[0]+=u'a'-u'A';const std::u16string marker=u"{drive_lower}";if(const auto at=text.find(marker);at!=std::u16string::npos)text.replace(at,marker.size(),drive);return text;
    };
    std::string row;unsigned rows=0;
    while(std::getline(corpus,row)){
        if(!row.empty() && row.back()=='\r')row.pop_back();const auto a=row.find('\t'),b=row.find('\t',a+1),c=row.find('\t',b+1);
        if(a==std::string::npos || b==std::string::npos || c==std::string::npos){require(false,"Malformed filename reference row");continue;}
        const auto input_text=row.substr(0,a);const abc::Value input=input_text=="#" ? abc::Value{abc::NilString{}} : abc::Value{decode(input_text)};
        const auto method=static_cast<abc::FileNameMethod>(std::stoul(row.substr(a+1,b-a-1)));const auto status=row.substr(b+1,c-b-1);const auto expected=substitute(decode(row.substr(c+1)));
        try{
            const auto actual=abc::file_name_info(files,input,method,{},{});
            require(status=="N" ? std::holds_alternative<abc::NilString>(actual) : status=="S" && std::holds_alternative<std::u16string>(actual) && std::get<std::u16string>(actual)==expected,"FileInfo oracle row "+std::to_string(rows)+", method "+std::to_string(static_cast<unsigned>(method))+", expected ["+abc::to_utf8(expected,true)+"], actual ["+(std::holds_alternative<std::u16string>(actual) ? abc::to_utf8(std::get<std::u16string>(actual),true) : "nil")+"]");
        }catch(const abc::Error& e){require(e.code==status,"FileInfo oracle row "+std::to_string(rows)+" expected "+status+", got "+e.code);}
        ++rows;
    }
    require(rows==396,"Every independent FileInfo filename reference row loaded");
    auto drive=resolved_root.root_name().u16string();
    require(abc::string_text(abc::file_name_info(files,drive+u"file.txt",abc::FileNameMethod::full,{},{}))==(resolved_root/"file.txt").u16string(),"Drive-relative paths use the execution directory for that drive");
    drive[0]=static_cast<char16_t>(drive[0]|32);auto lower=(resolved_root/"file.txt").u16string();lower[0]=drive[0];
    require(abc::string_text(abc::file_name_info(files,drive+u"file.txt",abc::FileNameMethod::full,{},{}))==lower,"Drive-relative paths retain the supplied drive letter case");
    {
        const auto long_path=resolved_root/"Long Native Directory Name";std::filesystem::create_directory(long_path);
        const auto needed=GetShortPathNameW(long_path.c_str(),nullptr,0);
        if(needed){std::wstring short_path(needed,L'\0');const auto length=GetShortPathNameW(long_path.c_str(),short_path.data(),needed);short_path.resize(length);
            if(length && short_path.find(L'~')!=std::wstring::npos){const std::u16string input(short_path.begin(),short_path.end());require(abc::string_text(abc::file_name_info(files,input+u"\\missing.txt",abc::FileNameMethod::full,{},{}))==(long_path/"missing.txt").u16string(),"Short names expand through an existing prefix even with a missing filename");}
        }
    }
#else
    struct Case{std::u16string input,name,extension,full,directory;};
    for(const auto& item:{
        Case{u"/a/b/c.tar.gz",u"c.tar.gz",u".gz",u"/a/b/c.tar.gz",u"/a/b"},
        Case{u"/a/b/..",u"..",u"",u"/a",u"/"},
        Case{u"/a/b/../",u"",u"",u"/a/",u"/a"},
        Case{u"//a///b/../file.",u"file.",u".",u"/a/file.",u"/a"},
        Case{u"/а/имя.два",u"имя.два",u".два",u"/а/имя.два",u"/а"},
        Case{u"/a:tag/file.ext",u"file.ext",u".ext",u"/a:tag/file.ext",u"/a:tag"},
        Case{u"/a\\b.ext",u"a\\b.ext",u".ext",u"/a\\b.ext",u"/"}}){
        require(abc::string_text(abc::file_name_info(files,item.input,abc::FileNameMethod::name,{},{}))==item.name,"Unix FileInfo preserves the supplied final name component");
        require(abc::string_text(abc::file_name_info(files,item.input,abc::FileNameMethod::extension,{},{}))==item.extension,"Unix FileInfo extension uses normalized full path");
        require(abc::string_text(abc::file_name_info(files,item.input,abc::FileNameMethod::full,{},{}))==item.full,"Unix full path collapses segments without requiring filesystem entries");
        require(abc::string_text(abc::file_name_info(files,item.input,abc::FileNameMethod::directory,{},{}))==item.directory,"Unix directory name uses the normalized absolute parent");
        require(abc::string_text(abc::file_name_info(files,item.input,abc::FileNameMethod::path,{},{}))==item.directory+(item.directory.back()==u'/' ? u"" : u"\\"),"Source ExtractFilePath appends a backslash even on Unix");
    }
    require(abc::string_text(abc::file_name_info(files,std::u16string(u"/a:tag/file.ext"),abc::FileNameMethod::drive,{},{}))==u"/a:","Source ExtractFileDrive uses the first colon in the directory name");
#endif
    const auto path=path_literal(root),file=path_literal(resolved_root/"file.tar.gz");
    result("begin ChDir("+path+");Writeln(ExtractFileName('x/../file.tar.gz'),' ',ExtractFileExt('x/../file.tar.gz'));Writeln(ExpandFileName('x/../file.tar.gz')="+file+");Writeln(ExtractFileDir('missing')=GetDir);Writeln(ExtractFilePath('missing')=GetDir+'\\');Writeln('[',ExtractFileName('part/.'),'][',ExtractFileName('part/'),']');end.","file.tar.gz .gz\nTrue\nTrue\nTrue\n[.][]\n");
    result("function ExtractFileName(s:string):integer:=7;begin Writeln(ExtractFileName('x'),' ',PABCSystem.ExtractFileName('abc.txt'),' ',PABCSystem.ExtractFileExt('abc.txt'));end.","7 abc.txt .txt\n");
    result("begin Writeln(ExtractFileName('a'),' ',ExtractFileExt('.hidden'),' ',ExtractFileName('Данные/файл.данные'));end.","a .hidden файл.данные\n");
    for(const auto& name:{"ExtractFileName","ExtractFileExt","ExtractFilePath","ExtractFileDir","ExtractFileDrive","ExpandFileName"}){
        runtime_error("begin "+std::string(name)+"(nil);end.","E_NIL");
        runtime_error("begin "+std::string(name)+"('');end.","E_IO");
        runtime_error("begin "+std::string(name)+"('a'#0'b');end.","E_IO");
        compile_error("begin Writeln('must never run');"+std::string(name)+"(True);end.","E_TYPE");
        compile_error("begin "+std::string(name)+"('a','b');end.","E_TYPE");
    }
    const auto volume=root.root_path().u16string();
    require(std::holds_alternative<abc::NilString>(abc::file_name_info(files,volume,abc::FileNameMethod::directory,{},{})),"Root FileInfo directory is a typed nil string");
    error([&]{(void)abc::file_name_info(files,volume,abc::FileNameMethod::path,{},{});},"E_NIL");
    error([&]{(void)abc::file_name_info(files,volume,abc::FileNameMethod::drive,{},{});},"E_NIL");
    abc::ExecutionOptions options;options.instruction_limit=2;error([&]{(void)abc::file_name_info(files,std::u16string(u"abc"),abc::FileNameMethod::full,{},options);},"E_LIMIT");
    options={};options.cancelled=[]{return true;};error([&]{(void)abc::file_name_info(files,std::u16string(u"abc"),abc::FileNameMethod::full,{},options);},"E_CANCELLED");
    error([&]{(void)abc::file_name_info(files,std::u16string(u"abc"),static_cast<abc::FileNameMethod>(99),{},{});},"E_BYTECODE");
    const auto before=std::filesystem::current_path();(void)run("begin ChDir("+path+");ExpandFileName('x');end.");require(std::filesystem::current_path()==before,"Filename helpers and execution ChDir leave the host working directory unchanged");
}

void directory_sequence_library() {
    const auto fixtures=std::filesystem::path(abc::from_utf8(__FILE__)).parent_path()/"fixtures";
    const auto verify_corpus=[&](const char* filename,std::size_t expected_rows){
    std::ifstream corpus(fixtures/filename);require(static_cast<bool>(corpus),"Directory wildcard reference corpus is present");
    std::string row;std::size_t rows=0;
    while(std::getline(corpus,row)){
        if(!row.empty() && row.back()=='\r')row.pop_back();const auto a=row.find('\t'),b=row.find('\t',a+1),c=row.find('\t',b+1);
        if(a==std::string::npos || b==std::string::npos || c==std::string::npos){require(false,"Invalid directory reference row");continue;}
        const auto pattern=row.substr(0,a),name=row.substr(a+1,b-a-1);const bool ignore=row[b+1]=='1',expected=row[c+1]=='1';
        require(abc::directory_pattern_matches(abc::from_utf8(pattern),abc::from_utf8(name),ignore,{})==expected,"Directory pattern '"+pattern+"' matches '"+name+"'");++rows;
    }
    require(rows==expected_rows,"Complete independent directory wildcard corpus loaded");
    };
    verify_corpus("directory-patterns.tsv",2886);
#ifndef _WIN32
    verify_corpus("directory-patterns-unix.tsv",544);
#endif
    const auto root=std::filesystem::temp_directory_path()/("abc-native-enumeration-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(root/"sub"/"deep");std::filesystem::create_directories(root/"empty");
    struct Cleanup{std::filesystem::path path;~Cleanup(){std::error_code ec;std::filesystem::remove_all(path,ec);}} cleanup{root};
    for(const auto& name:{"a.txt","b.bin","plain",".hidden","sub/c.txt","sub/deep/d.txt"}){std::ofstream out(root/name);out<<name;}
    const auto quote=[](const std::filesystem::path& p){auto text=abc::to_utf8(p.u16string());std::string result="'";for(char c:text){result+=c;if(c=='\'')result+=c;}return result+"'";};
    const auto path=quote(root),file=quote(root/"a.txt"),missing=quote(root/"missing");
    result("begin Writeln(EnumerateFiles("+path+").Count,' ',EnumerateAllFiles("+path+").Count,' ',EnumerateDirectories("+path+").Count,' ',EnumerateAllDirectories("+path+").Count);end.","4 6 2 3\n");
    result("begin Writeln(EnumerateFiles("+path+",'*.txt').Count,' ',EnumerateAllFiles("+path+",'*.txt').Count,' ',EnumerateFiles("+path+",'').Count,' ',EnumerateFiles("+path+",'.').Count);end.","1 3 4 4\n");
    result("begin Writeln(EnumerateFiles("+path+",'sub/*.txt').Count,' ',PABCSystem.EnumerateAllFiles("+path+",'sub/*.txt').Count,' ',EnumerateFiles("+path+",'empty/').Count);end.","1 2 0\n");
    result("begin var s:sequence of string:=EnumerateFiles("+path+");Writeln(s.Count,' ',s.Count,' ',s.Contains("+file+"));var n:=0;foreach var a in s do foreach var b in s do n+=1;Writeln(n);end.","4 4 True\n16\n");
    result("begin var s:=EnumerateAllFiles("+path+");ChDir("+quote(root/"sub")+");Writeln(s.Count,' ',s.Take(0).Count,' ',s.Take(1).Count,' ',s.Count);end.","6 0 1 6\n");
    result("function EnumerateFiles(path:string):integer:=9;begin Writeln(EnumerateFiles("+path+"),' ',PABCSystem.EnumerateFiles("+path+").Count);end.","9 4\n");
    result("begin var EnumerateFiles:()->integer:=()->8;Writeln(EnumerateFiles(),' ',PABCSystem.EnumerateDirectories("+path+").Count);end.","8 2\n");
    result("function PathValue:string;begin Write('P');Result:="+path+";end;function Pattern:string;begin Write('S');Result:='*.txt';end;begin Writeln(EnumerateFiles(PathValue,Pattern).Count);end.","PS1\n");
    {
        std::error_code ec;std::filesystem::create_directory_symlink(root/"sub",root/"alias",ec);
        if(!ec){result("begin Writeln(EnumerateAllFiles("+path+").Count,' ',EnumerateAllDirectories("+path+").Count);end.","8 5\n");std::filesystem::remove(root/"alias");}
    }
    for(const auto& source:{"begin EnumerateFiles(1);end.","begin EnumerateFiles('a',True);end.","begin EnumerateAllFiles;end.","begin EnumerateDirectories('a','*');end.","begin var s:sequence of integer:=EnumerateFiles('a');end."})compile_error(source,"E_TYPE");
    for(const auto& source:{"EnumerateFiles(nil)","EnumerateFiles('missing',nil)"})runtime_error("begin "+std::string(source)+";end.","E_NIL");
    for(const auto& value:{missing,file,std::string("''")})runtime_error("begin EnumerateFiles("+value+").Take(0).Count;end.","E_IO");
    runtime_error("begin EnumerateFiles("+path+",'/rooted');end.","E_IO");
    {
        auto p=abc::compile("begin Write('before');EnumerateFiles("+missing+");Write('after');end.");std::istringstream in;std::ostringstream out;error([&]{abc::execute(p,in,out);},"E_IO");require(out.str()=="before","Missing directory fails eagerly before sequence consumption");
    }
    auto p=abc::compile("begin var s:=EnumerateFiles("+path+");end.");auto op=std::find_if(p.code.begin(),p.code.end(),[](const auto& i){return i.op==abc::Op::directory_sequence;});
    require(op!=p.code.end(),"Directory enumeration has typed bytecode metadata");const auto type=op->type;
    for(int kind=0;kind<4;++kind){auto bad=p;for(auto& i:bad.code)if(i.op==abc::Op::directory_sequence){if(kind==0)i.type=abc::Type::integer;if(kind==1)i.operand=4;if(kind==2)i.operand=0x100;}if(kind==3)bad.types[static_cast<unsigned>(type)-64].element=abc::Type::integer;error([&]{abc::verify(bad);},"E_BYTECODE");}
    abc::Values values{p,10000};abc::FileContext files;auto prototype=abc::directory_sequence_create(values,files,type,abc::DirectorySequenceMethod::files,root.u16string(),std::u16string(u"*.*"),{});
    auto first=abc::sequence_begin(values,prototype),second=abc::sequence_begin(values,prototype);std::weak_ptr<abc::DirectorySequenceState> weak=second->sequence->directory;
    require(!abc::sequence_known_length(first,{}),"Directory enumeration does not shortcut Count");
    require(abc::sequence_resume(values,first,0,{}) && abc::sequence_resume(values,second,0,{}),"Concurrent directory cursors start independently");
    const auto current=abc::sequence_at(values,first,0,{});require(std::get<std::u16string>(current)==std::get<std::u16string>(abc::sequence_at(values,first,0,{})),"Directory Current does not advance the cursor");
    second.reset();require(weak.expired(),"Cursor lease releases directory state and native handles");
    abc::ExecutionOptions options;options.cancelled=[]{return true;};error([&]{(void)abc::sequence_resume(values,first,1,options);},"E_CANCELLED");
    options={};options.instruction_limit=1;error([&]{(void)abc::directory_pattern_matches(u"*a*",u"abcdef",false,options);},"E_LIMIT");
}

void console_tuple_functions() {
    // PABCSystem.pas 7452..7551 builds each tuple from scalar reads, left to right.
    for(unsigned count=2;count<=4;++count)for(const auto& kind:{"Integer","Real","Char","String"})for(bool newline:{false,true})for(bool prompt:{false,true}){
        const std::string type=kind,name=std::string(newline ? "Readln" : "Read")+kind+std::to_string(count);
        std::string input,expected="(",tail;
        for(unsigned i=1;i<=count;++i){
            if(i>1)expected+=",";
            if(type=="Integer" || type=="Real"){
                const auto value=std::to_string(i)+(type=="Real" ? ".5" : "");input+=(i>1 ? " " : "")+value;expected+=value;
            }else if(type=="Char"){input+=static_cast<char>('a'+i-1);expected+=static_cast<char>('a'+i-1);}
            else {const auto value="line"+std::to_string(i);input+=value+"\n";expected+=value;}
        }
        if(type=="String"){input+="next\n";tail="next";}
        else {input+=" rest\nnext\n";tail=newline ? "next" : " rest";}
        const auto source="begin var t:="+name+(prompt ? "('Prompt:')" : "()")+";Writeln(t,'|',ReadString);end.";
        result(source,(prompt ? "Prompt: " : "")+expected+")|"+tail+"\n",input);
    }
    result("begin Writeln(ReadInteger2,' ',PABCSystem.ReadInteger3,' ',PABCSystem.ReadInteger4());end.","(1,2) (3,4,5) (6,7,8,9)\n","1 2 3 4 5 6 7 8 9\n");
    result("begin var t:(real,real):=ReadlnReal2;var a:=Arr(ReadChar2);var l:=new List<(string,string)>;l.Add(ReadString2);Writeln(t,' ',a,' ',l);end.","(1.5,2.5) [(A,B)] [( tail,next)]\n","1.5 2.5 unused\nAB tail\nnext\n");
    result("function ReadInteger2:integer:=99;function ReadInteger:integer:=88;begin Writeln(ReadInteger2,' ',PABCSystem.ReadInteger2);end.","99 (1,2)\n","1 2\n");
    result("type Pair=(integer,integer);function Input:Pair:=ReadlnInteger2;begin var f:()->Pair:=()->ReadInteger2;Writeln(Input,' ',f());end.","(1,2) (3,4)\n","1 2 tail\n3 4\n");
    result("begin var ReadInteger2:()->integer:=()->7;Writeln(ReadInteger2(),' ',PABCSystem.ReadInteger2());end.","7 (1,2)\n","1 2\n");
    result("function Prompt:string;begin Write('P');PrintDelimDefault:='|';Result:=ReadString;end;begin Writeln(ReadInteger2(Prompt));end.","Pnumbers|(3,4)\n","numbers\n3 4\n");
    result("begin PrintDelimDefault:='|';Writeln(ReadInteger2(nil),' ',ReadInteger2(''));end.","nil||(1,2) (3,4)\n","1 2 3 4\n");
    result("begin Writeln(ReadInteger2('X'));end.","X (1,2)\n","1 2\n");
    result("begin var t:=ReadChar3;Writeln(Ord(t.Item1),' ',Ord(t.Item2),' ',Ord(t.Item3));end.","65535 65535 65535\n");
    result("begin Writeln(ReadlnString4,' ',ReadString3);end.","(,,,) (,,)\n");
    result("begin var t:=ReadChar3;Writeln(Ord(t.Item1),' ',Ord(t.Item2),' ',Ord(t.Item3));end.","65 13 10\n","A\r\n");
    result("begin var t:=ReadlnChar2;Writeln(Ord(t.Item1),' ',Ord(t.Item2),' ',ReadString);end.","65 13 B\n","A\r\nB\n");
    for(const auto& source:{"begin ReadInteger2(1);end.","begin ReadReal3(True);end.","begin ReadChar4('a','b');end.","begin ReadString2('a','b');end.","begin var p:(int64,int64):=ReadInteger2;end.","begin var p:integer:=ReadInteger2;end.","begin ReadInteger2.Item1:=1;end."})compile_error(source,"E_TYPE");
    for(const auto& source:{"begin ReadInteger1;end.","begin ReadInteger5;end.","begin ReadInt642;end.","begin ReadBoolean2;end.","begin ReadLexem2;end."})compile_error(source,"E_NAME");
    for(const auto& input:{"","1","1 bad","1 2147483648"})error([&]{(void)run("begin ReadInteger2;end.",input);},"E_INPUT");
    error([&]{(void)run("begin ReadReal3;end.","1.5 2.5 invalid");},"E_INPUT");
    {
        auto p=abc::compile("begin\nvar t:=ReadInteger3('Prompt:');\nWriteln(t);\nend.");std::istringstream in("1 bad 3");std::ostringstream out;
        try{abc::execute(p,in,out);require(false,"Tuple input must fail at its second element");}catch(const abc::Error& e){require(e.code=="E_INPUT" && e.location.line==2,"Tuple element failures retain call-site location");}
        require(out.str()=="Prompt: ","Tuple prompt appears once before an input failure and no tuple is published");
    }
    {
        auto p=abc::compile("begin ReadInteger2('abc');end.");abc::ExecutionOptions options;options.output_limit=2;std::istringstream in("1 2");std::ostringstream out;
        error([&]{abc::execute(p,in,out,options);},"E_LIMIT");require(in.peek()=='1',"Tuple prompt output failure occurs before consuming input");
    }
    {
        auto p=abc::compile("begin ReadInteger2;end.");abc::ExecutionOptions options;options.cancelled=[] {return true;};std::istringstream in("1 2");std::ostringstream out;
        error([&]{abc::execute(p,in,out,options);},"E_CANCELLED");require(in.peek()=='1',"Cancelled tuple input consumes no input");
    }
}

void console_functions() {
    result("begin var a:=ReadInteger; var b:=ReadInt64(); var c:=ReadReal; var d:=ReadBoolean; Writeln(a,' ',b,' ',c,' ',d); Writeln('[',ReadString,']'); Writeln(ReadlnString()); end.","12 2147483648 1.25 True\n[ tail]\nnext\n","12 2147483648 1.25 TRUE tail\nnext\n");
    result("begin Writeln(ReadlnInteger,' ',ReadlnInt64(),' ',ReadlnReal,' ',ReadlnBoolean); end.","12 2147483648 1.5 False\n","12 ignored\n2147483648 ignored\n1.5 ignored\nFalse ignored\n");
    result("begin Writeln(Ord(ReadChar),' ',Ord(ReadlnChar())); Writeln(ReadString); Writeln(ReadlnString); end.","65 32\nfirst\nsecond\n","A tail\nfirst\nsecond\n");
    result("begin Writeln(ReadLexem,'|',ReadLexem()); Writeln('[',ReadString,']'); end.","one|два\n[ tail]\n","  one\tдва tail\n");
    result("begin Writeln('[',ReadString,'] [',ReadlnString,'] ',Ord(ReadChar),' ',Ord(ReadlnChar)); end.","[] [] 65535 65535\n");
    result("begin Writeln(ReadString,'|',ReadString,'|',ReadlnString); end.","one|two|three\n","one\rtwo\nthree\r\n");
    result("begin var n:=PABCSystem.ReadInteger(); var s:=PABCSystem.ReadString; Writeln(n,' [',s,']'); end.","4 [ tail]\n","4 tail\n");
    result("begin var n:=ReadInteger('Число:'); Writeln(n); var s:=ReadString('Строка:'); Writeln('[',s,']'); end.","Число: 7\nСтрока: [ rest]\n","7 rest\n");
    result("begin Writeln(ReadlnInteger(''),' ',ReadlnReal('Real:'),' ',ReadlnBoolean('Flag:')); end."," Real: Flag: 7 1.5 True\n","7 tail\n1.5 tail\nTrue tail\n");
    result("begin var p:string:=nil; var s:=ReadString(p); Writeln(s); end.","nil line\n","line\n");
    result("begin Writeln(Ord(ReadChar('Char:')),' ',Ord(ReadlnChar('End:'))); Writeln(ReadlnString('Next:')); end.","Char: End: 65 32\nNext: next\n","A ignored\nnext\n");
    result("function ReadInteger:integer; begin Result:=9; end; begin Writeln(ReadInteger,' ',PABCSystem.ReadInteger); end.","9 7\n","7\n");
    error([&]{(void)run("begin ReadLexem; end.");},"E_INPUT");
    error([&]{(void)run("begin ReadInteger; end.","no\n");},"E_INPUT");
    for (const auto source:{"begin ReadInteger(1); end.","begin ReadlnString(1); end.","begin ReadChar(true); end.","begin ReadLexem('prompt'); end.","begin ReadReal('a','b'); end.","begin var n:integer:=ReadInt64; end."}) compile_error(source,"E_TYPE");
    abc::ExecutionOptions options; options.output_limit=2;
    error([&]{(void)run("begin ReadInteger('abc'); end.","7\n",options);},"E_LIMIT");
    std::istringstream input; std::ostringstream output;
    auto program=abc::compile("begin Writeln('before ',1 div 0); end.");
    error([&]{abc::execute(program,input,output);},"E_DIV_ZERO");
    require(output.str().empty(),"Write arguments are evaluated before the first output");
    result("begin Writeln(1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17); end.","1234567891011121314151617\n");
    program=abc::compile("begin Writeln(1); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::console_output) instruction.type=abc::Type::integer;
    error([&]{abc::verify(program);},"E_BYTECODE");
}

void console_input() {
    result("begin var a,b:integer; var x:real; var flag:boolean; Read(a,b,x,flag); Writeln(a,' ',b,' ',x,' ',flag); var s:string; Read(s); Writeln('[',s,']'); Readln; Readln(s); Writeln(s); end.","12 -3 1.5 True\n[ rest]\nnext\n","12 -3 1.5 TRUE rest\nnext\n");
    result("begin var a,b:integer; Readln(a,b); Writeln(a,' ',b); var s:string; Readln(s); Writeln(s); end.","1 2\nnext\n"," 1 2 ignored\nnext\n");
    result("begin var n:integer; Readln(n); Writeln(n); end.","42\n","\n  \t\n42 tail\n");
    result("begin var s:string; Read(s); Writeln('[',s,']'); Read(s); Writeln('[',s,']'); Readln(); Readln(s); Writeln(s); end.","[  first line]\n[]\nnext\n","  first line\r\nnext\r\n");
    result("begin Readln; Readln(); var n:integer; Readln(n); Writeln(n); end.","7\n","skip\nignore\n7\n");
    result("begin Readln; Readln(); var c:char; Read(c); var s:string; Read(s); Writeln(Ord(c),' ',s.Length,' ',Ord(s[1])); end.","65535 1 65535\n");
    result("begin var c,d:char; Read(c,d); Writeln(Ord(c),' ',Ord(d)); Readln; Readln(c); Writeln(Ord(c)); end.","55356 57101\n10\n","🌍\n\n");
    result("begin var c:char; Readln(c); Writeln(Ord(c)); var s:string; Readln(s); Writeln(s); end.","13\nnext\n","\r\nnext\n");
    result("begin var a:byte; var b:shortint; var c:smallint; var d:word; var e:longword; var f:uint64; var g:int64; Readln(a,b,c,d,e,f,g); Writeln(a,' ',b,' ',c,' ',d,' ',e,' ',f,' ',g); end.","255 -128 -32768 65535 4294967295 18446744073709551615 -9223372036854775808\n","255 -128 -32768 65535 4294967295 18446744073709551615 -9223372036854775808\n");
    result("var a:array of integer; function Index:integer; begin Writeln(a[0]); Result:=1; end; begin a:=Arr(0,0); Read(a[0],a[Index()]); Writeln(a[0],' ',a[1]); end.","9\n9 8\n","9 8\n");
    result("type R=record n:integer; end; begin var r:R; var a:=Arr(0); Readln(r.n,a[0]); Writeln(r.n,' ',a[0]); end.","8 9\n","8 9 tail\n");
    result("uses Arrays; begin var a:=new integer[3]; ReadArray(a); a.Writeln(','); var s:string; Readln(s); Writeln(s); end.","1,2,3\nnext\n","1 2\n3 tail\nnext\n");
    result("uses Arrays; begin var a:=new real[3]; Arrays.ReadArray(a); a.Writeln(','); end.","1.5,-2,30\n","1.5 -2 3e1\n");
    result("uses Arrays; begin var a:=new string[3]; ReadArray(a); WritelnArray(a,'|'); var s:string; Readln(s); Writeln(s); end.","one two||\nnext\n","one two\nnext\n");
    result("uses Arrays; begin var a:=new integer[0]; ReadArray(a); var n:integer; Readln(n); Writeln(n); end.","5\n","skip\n5\n");
    result("uses Arrays; begin var n:integer; Read(n); var a:=new integer[2]; ReadArray(a); Writeln(n,' ',a[0],' ',a[1]); end.","7 8 9\n","7 8 9 tail\n");
    result("uses Arrays; var a:array of integer; function Source:array of integer; begin Writeln('array'); Result:=a; end; begin a:=new integer[2]; ReadArray(Source()); a.Writeln; end.","array\n1 2\n","1 2\n");
    error([&]{(void)run("begin var l:=new List<integer>; l.Add(1); foreach var x in l do Read(l[0]); end.","9\n");},"E_MODIFIED");
    runtime_error("uses Arrays; begin var a:array of integer; ReadArray(a); end.","E_NIL");
    error([&]{(void)run("uses Arrays; begin var a:=new integer[2]; ReadArray(a); end.","1\n");},"E_INPUT");
    for (const auto input:{"256\n","-1\n","1.5\n","bad\n"}) error([&]{(void)run("begin var b:byte; Read(b); end.",input);},"E_INPUT");
    result("begin Read; Read(); Writeln('ok'); end.","ok\n");
    for (const auto source:{"begin var n:integer; Read(n,1); end.","begin var a:=Arr(1); Read(a); end.","begin for var i:=1 to 2 do Read(i); end.","begin foreach var c in 'ab' do Readln(c); end.","uses Arrays; begin var a:=new byte[2]; ReadArray(a); end.","uses Arrays; begin ReadArray(Arr(1),2); end."}) compile_error(source,"E_TYPE");
    compile_error("begin var a:=Arr(1); ReadArray(a); end.","E_NAME");
    std::istringstream input("9 8\n"); std::ostringstream output;
    auto program=abc::compile("var a:array of integer; function Bad:integer; begin Write(a[0]); Result:=0; end; begin a:=Arr(0); var b:array of integer; Read(a[0],b[Bad()]); end.");
    error([&]{abc::execute(program,input,output);},"E_NIL");
    require(output.str()=="9","Earlier console input occurs before evaluating a later receiver, matching source lowering");
    program=abc::compile("begin var n:integer; Readln(n); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::read_console) instruction.operand=0;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin var n:integer; Read(n); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::ref_local) instruction.op=abc::Op::load;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("uses Arrays; begin ReadArray(new integer[1]); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::read_array) instruction.operand=1;
    error([&]{abc::verify(program);},"E_BYTECODE");
    result("begin var a:integer; Readln(a,a,a,a,a,a,a,a,a,a,a,a,a,a,a,a); Writeln(a); end.","16\n","1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16\n");
    compile_error("begin var a:integer; Read(a,a,a,a,a,a,a,a,a,a,a,a,a,a,a,a,a); end.","E_TYPE");
    error([&]{(void)run("begin var s:string; Read(s); end.",std::string(1'048'577,'x'));},"E_LIMIT");
    error([&]{(void)run("begin var c:char; Read(c); end.","\xff\n");},"E_INPUT");
    abc::ExecutionOptions options; std::size_t polls=0; options.cancelled=[&]{return ++polls>8;};
    error([&]{(void)run("begin var n:integer; Read(n); end.",std::string(2048,' ')+'1'+"\n",options);},"E_CANCELLED");
}

void bitwise_operations() {
    result("begin Writeln(12 and 10,' ',12 or 10,' ',12 xor 10,' ',not 0,' ',not -1); Writeln(-8 shr 1,' ',1 shl 31,' ',1 shl 32,' ',1 shl -1,' ',-8 shr -1); end.","8 14 6 -1 0\n-4 -2147483648 1 -2147483648 -1\n");
    result("begin var a:int64:=1; Writeln(a shl 63,' ',a shl 64,' ',a shl 65,' ',(-9223372036854775808) shr 63); Writeln(not -9223372036854775808,' ',(not a) shr 1); end.","-9223372036854775808 1 2 -1\n9223372036854775807 -1\n");
    result("begin var u:longword:=MaxLongWord; var one:longword:=1; var mask:longword:=2147483648; var x:longword:=u and mask; Writeln(x,' ',not u,' ',u shr 31,' ',one shl 31,' ',one shl 32); var y:longword:=u xor u; Writeln(y); end.","2147483648 0 1 2147483648 1\n0\n");
    result("begin var u:uint64:=MaxUInt64; var one:uint64:=1; Writeln(u shr 63,' ',one shl 63,' ',one shl 64,' ',not u,' ',u and 255,' ',255 and u); Writeln(u xor u,' ',u or one); end.","1 9223372036854775808 1 0 255 255\n0 18446744073709551615\n");
    result("begin var a:byte:=240; var b:byte:=15; var c:byte:=a or b; var n:byte:=not a; Writeln(c,' ',n,' ',a and b,' ',a xor b,' ',a shl 8); end.","255 15 0 255 61440\n");
    result("begin var a:shortint:=-128; var b:shortint:=1; var n:shortint:=not a; var c:shortint:=a or b; Writeln(n,' ',c,' ',a shr 1); var s:smallint:=-32768; var t:smallint:=not s; var w:word:=65535; var z:word:=not w; Writeln(t,' ',z,' ',w shl 1); end.","127 -127 -64\n32767 0 131070\n");
    result("begin var a:byte:=240; var b:word:=3855; var w:word:=a or b; var s:shortint:=-1; var t:smallint:=s and a; Writeln(w,' ',t); end.","4095 240\n");
    result("begin Writeln(true xor false,' ',true xor true,' ',false xor false); Writeln(1+2 shl 2,' ',8 shr 1+1,' ',1 or 2 and 4,' ',not 1 and 3); end.","True False False\n9 5 1 2\n");
    result("var trace:string; function A:integer; begin trace:=trace+'A'; Result:=0; end; function B:integer; begin trace:=trace+'B'; Result:=2; end; function F:boolean; begin trace:=trace+'F'; Result:=true; end; begin Writeln(A() and B(),' ',trace); trace:=''; Writeln(true xor F(),' ',trace); trace:=''; Writeln(A() shl B(),' ',trace); end.","0 AB\nFalse F\n0 AB\n");
    result("begin var a:byte:=7; var b:byte:=not not a; Writeln(b); var shift:word:=32; Writeln(1 shl shift); end.","7\n1\n");
    for (const auto source:{"begin Writeln(1.0 and 2); end.","begin Writeln(true xor 1); end.","begin Writeln(not 'a'); end.","begin Writeln('a' shl 1); end.","begin var n:int64:=2; Writeln(1 shl n); end.","begin var n:integer:=2; var u:uint64:=3; Writeln(u and n); end.","begin Writeln(1 shr true); end."}) compile_error(source,"E_TYPE");
    auto program=abc::compile("begin Writeln(1 shl 2); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::shift_left) instruction.type=abc::Type::byte;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin Writeln(1 and 2); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::bit_and) instruction.type=abc::Type::real;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin Writeln(not 1); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::bit_not) instruction.operand=1;
    error([&]{abc::verify(program);},"E_BYTECODE");
}

void array_output() {
    result("uses Arrays; begin var a:=Arr(1,2,3); WriteArray(a); Writeln('|'); WritelnArray(a,';'); a.Write('/'); Writeln; a.Writeln; end.","1 2 3|\n1;2;3\n1/2/3\n1 2 3\n");
    result("uses Arrays; begin Arrays.WriteArray(Arr(true,false),','); Writeln; Arrays.WritelnArray(Arr('Я','A'),''); end.","True,False\nЯA\n");
    result("uses Arrays; begin var a:=new integer[0]; WriteArray(a,'x'); WritelnArray(a,'x'); a.Write; a.Writeln; var b:array of integer:=nil; WriteArray(b); WritelnArray(b); end.","\n\n\n");
    result("uses Arrays; begin var s:string:=nil; var a:=Arr('abc',s,''); WritelnArray(a,'|'); WritelnArray(Arr(1,2),s); end.","abc|nil|\n1nil2\n");
    result("uses Arrays; begin var b:byte:=255; var s:shortint:=-128; var w:word:=65535; var u:uint64:=MaxUInt64; WritelnArray(Arr(b,b)); WritelnArray(Arr(s,s)); WritelnArray(Arr(w)); WritelnArray(Arr(u)); WritelnArray(Arr(0.5,1.5)); end.","255 255\n-128 -128\n65535\n18446744073709551615\n0.5 1.5\n");
    result("uses Arrays; var a:array of integer; var trace:string; function Source:array of integer; begin trace:=trace+'A'; Result:=a; end; function Delim:string; begin trace:=trace+'D'; SetLength(a,0); Result:=','; end; begin a:=Arr(1,2); WritelnArray(Source(),Delim()); Writeln(trace,' ',a.Length); end.","1,2\nAD 0\n");
    result("uses Arrays; procedure WriteArray(a:array of integer); begin Writeln('own'); end; begin WriteArray(Arr(1)); Arrays.WritelnArray(Arr(2,3),','); end.","own\n2,3\n");
    runtime_error("uses Arrays; begin var a:array of integer; a.Write; end.","E_NIL");
    runtime_error("uses Arrays; begin var a:array of integer; a.Writeln; end.","E_NIL");
    compile_error("begin WriteArray(Arr(1)); end.","E_NAME");
    compile_error("uses Arrays; begin WritelnArray(1); end.","E_TYPE");
    compile_error("uses Arrays; begin WritelnArray(Arr(1),2); end.","E_TYPE");
    compile_error("uses Arrays; begin var l:=new List<integer>; WritelnArray(l); end.","E_TYPE");
    compile_error("uses Arrays; begin WritelnArray(Arr(1),' ',2); end.","E_TYPE");
    result("uses Arrays; type R=record x:integer; end; begin var a:=new R[1]; WritelnArray(a); end.","(0)\n");
    compile_error("uses Arrays; begin var x:=WritelnArray(Arr(1)); end.","E_TYPE");
    abc::ExecutionOptions options; options.output_limit=4;
    error([&]{(void)run("uses Arrays; begin WritelnArray(Arr(1,2,3),'|'); end.","",options);},"E_LIMIT");
    auto program=abc::compile("uses Arrays; begin WritelnArray(Arr(1)); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::write_array) instruction.operand=4;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("uses Arrays; begin WritelnArray(Arr(1)); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::write_array) instruction.type=abc::Type::integer;
    error([&]{abc::verify(program);},"E_BYTECODE");
    std::size_t polls=0; options.output_limit=1'048'576; options.cancelled=[&]{return ++polls>8;};
    error([&]{(void)run("uses Arrays; begin WritelnArray(new integer[2000],''); end.","",options);},"E_CANCELLED");
}

void extended_math() {
    result("begin Writeln(GCD(0,0),' ',GCD(-84,30),' ',GCD(30,-84),' ',GCD(-17,0)); Writeln(LCM(-12,18),' ',LCM(0,0),' ',LCM(17,19)); end.","0 6 6 17\n36 0 323\n");
    result("begin var a:int64:=9223372036854775806; Writeln(GCD(a,6),' ',GCD(MaxInt64,0),' ',LCM(MaxInt64,1)); Writeln(LCM(-9223372036854775808,0),' ',LCM(0,-9223372036854775808)); end.","6 9223372036854775807 9223372036854775807\n0 0\n");
    result("begin var b:byte:=84; var w:word:=30; var u:longword:=4294967295; Writeln(GCD(b,w),' ',GCD(u,15),' ',LCM(b,w)); end.","6 15 420\n");
    result("begin Writeln(Hypot(3,4),' ',Hypot(-3,-4),' ',Hypot(0,0)); Writeln(Hypot(1e300,1e300)>1e300,' ',Hypot(1e-300,0)>0); end.","5 5 0\nTrue True\n");
    result("begin Writeln(Atan2(0,1),' ',Abs(Atan2(1,0)-Pi/2)<1e-15,' ',Abs(Atan2(-1,0)+Pi/2)<1e-15,' ',Abs(Atan2(0,-1)-Pi)<1e-15); end.","0 True True True\n");
    result("begin Writeln(Lerp(10,20,0),' ',Lerp(10,20,0.25),' ',Lerp(10,20,1),' ',Lerp(10,20,2)); Writeln(Remap(5,0,10,100,200),' ',Remap(5,10,0,0,100),' ',Remap(20,0,10,0,1)); end.","10 12.5 20 30\n150 50 2\n");
    result("begin Writeln(PABCSystem.GCD(84,30),' ',PABCSystem.LCM(6,8),' ',PABCSystem.Hypot(5,12),' ',PABCSystem.Lerp(0,10,0.5),' ',PABCSystem.Remap(1,0,2,10,20)); end.","6 24 13 5 15\n");
    result("begin Writeln(LCM(3037000499,3037000500)); end.","9223372033963249500\n");
    for (const auto source:{"begin GCD(-2147483648,0); end.","begin GCD(1,-2147483648); end.","begin GCD(-9223372036854775808,0); end.","begin LCM(-9223372036854775808,1); end.","begin LCM(1,-9223372036854775808); end.","begin LCM(MaxInt64,2); end.","begin LCM(3037000500,3037000501); end."}) runtime_error(source,"E_OVERFLOW");
    runtime_error("begin Remap(1,2,2,0,1); end.","E_DIV_ZERO");
    runtime_error("begin Hypot(MaxReal,MaxReal); end.","E_OVERFLOW");
    runtime_error("begin Lerp(-MaxReal,MaxReal,1.0); end.","E_OVERFLOW");
    for (const auto source:{"begin GCD(1.0,2.0); end.","begin var a:int64:=GCD(MaxUInt64,1); end.","begin LCM(1.0,2); end.","begin var i:integer:=LCM(1,2); end.","begin var a:int64:=2; var i:integer:=GCD(a,2); end.","begin Atan2(1); end.","begin Hypot('abc',2); end.","begin Lerp(0,1,true); end.","begin Remap(1,0,2,10); end."}) compile_error(source,"E_TYPE");
    try { (void)run("begin\n GCD(-2147483648,0);\nend."); require(false,"Expected bilingual GCD overflow"); }
    catch (const abc::Error& e) { require(e.code=="E_OVERFLOW" && e.location.line==2 && !e.russian.empty(),"Math overflow preserves location and both languages"); }
}

void sequence_mutations() {
    result("begin var a:=Arr(1,2,3,4,5); var b:=a; Reverse(a); foreach var x in b do Write(x); Writeln; Reverse(a,1,3); foreach var x in a do Write(x); end.","54321\n52341");
    result("begin var a:=Arr(1,2); Reverse(a,2,0); Reverse(a,0,0); Writeln(a[0],a[1]); var b:=new integer[0]; Reverse(b); Reverse(b,0,0); end.","12\n");
    result("begin var s:string:='abcde'; var t:=s; Reverse(s,2,3); Writeln(s,' ',t); Reverse(s); Reverse(s,6,0); Writeln(s); end.","adcbe abcde\nebcda\n");
    result("begin var s:='a'#0'b'; Reverse(s); Writeln(s[1],' ',Ord(s[2]),' ',s[3]); end.","b 0 a\n");
    result("begin var s:=#55356#57101; Reverse(s); Writeln(Ord(s[1]),' ',Ord(s[2])); end.","57101 55356\n");
    result("type R=record s:string; end; begin var r:R; r.s:='abc'; PABCSystem.Reverse(r.s); Writeln(r.s); var a:=Arr('xy','zz'); Reverse(a[0]); Writeln(a[0]); end.","cba\nyx\n");
    result("begin var l:=new List<integer>; l.Add(1); l.Add(2); l.Add(3); Reverse(l); l.Reverse(1,2); foreach var x in l do Write(x); l.Reverse; foreach var x in l do Write(x); end.","312213");
    result("begin var a:=Arr(1,2,3,4,5); SetRandomSeed(1); Shuffle(a); foreach var x in a do Write(x); Writeln(' ',Random(100)); end.","43512 65\n");
    result("begin var a:=Arr(1,2,3,4,5); SetRandomSeed(1); var b:=a.Shuffle; Writeln(a=b); foreach var x in b do Write(x); end.","True\n43512");
    result("begin var l:=new List<integer>; for var i:=1 to 5 do l.Add(i); SetRandomSeed(1); var b:=l.Shuffle(); Writeln(l=b); foreach var x in l do Write(x); end.","True\n43512");
    result("begin SetRandomSeed(1); var a:=new integer[0]; Shuffle(a); var l:=new List<integer>; l.Add(7); foreach var x in l do Shuffle(l); Writeln(l[0],' ',Random(100)); end.","7 24\n");
    result("begin var a:=7; var b:=9; PABCSystem.Swap(a,b); Writeln(a,' ',b); Swap(a,a); Writeln(a); end.","9 7\n9\n");
    result("begin var a:=Arr(1,2); var b:=Arr(8,9); var old:=a; Swap(a,b); Writeln(a[0],' ',b=old); var same:=a.Swap(0,1); Writeln(same=a,' ',a[0],a[1]); end.","8 True\nTrue 98\n");
    result("type R=record x:integer; s:string; a:array of integer; end; begin var a:=new R[2]; a[0].x:=1; a[0].s:='one'; a[0].a:=Arr(5); a[1].x:=2; a[1].s:='two'; a[1].a:=Arr(6); Reverse(a); Writeln(a[0].x,' ',a[1].s); a[0].x:=8; Writeln(a[1].x); Swap(a[0],a[1]); Writeln(a[0].x,' ',a[1].s,' ',a[0].a[0]); end.","2 one\n1\n1 two 5\n");
    result("type R=record x:integer; end; var a:array of R; procedure Test(var x:integer); begin Reverse(a); Writeln(x); end; begin a:=new R[2]; a[0].x:=4; a[1].x:=8; Test(a[0].x); Writeln(a[0].x); end.","8\n8\n");
    result("var trace:string; function I:integer; begin trace:=trace+'I'; Result:=0; end; function J:integer; begin trace:=trace+'J'; Result:=1; end; begin var a:=Arr(2,4); Swap(a[I()],a[J()]); Writeln(trace,' ',a[0],a[1]); end.","IJ 42\n");
    result("var a:array of integer; var old:array of integer; function First:integer; begin Result:=0; end; function Last:integer; begin a:=Arr(7,8); Result:=1; end; begin a:=Arr(1,2); old:=a; Swap(a[First()],a[Last()]); Writeln(old[0],' ',a[1]); end.","2 8\n");
    result("var a:array of integer; function Start:integer; begin SetLength(a,0); Result:=1; end; begin a:=Arr(1,2,3,4); var old:=a; Reverse(a,Start(),2); foreach var x in old do Write(x); Writeln(' ',a.Length); end.","1324 0\n");
    result("var s:string; function Start:integer; begin s:='xyz'; Result:=1; end; begin s:='abc'; Reverse(s,Start(),2); Writeln(s); end.","yxz\n");
    result("begin var a:array of integer:=nil; var b:=Arr(4); Swap(a,b); Writeln(a[0],' ',b=nil); end.","4 True\n");
    for (const auto source:{"begin var a:array of integer; Reverse(a); end.","begin var l:List<integer>; Shuffle(l); end.","begin var s:string:=nil; Reverse(s); end.","begin var a:array of integer; a.Swap(0,0); end."}) runtime_error(source,"E_NIL");
    for (const auto source:{"begin var a:=Arr(1,2); Reverse(a,-1,0); end.","begin var a:=Arr(1,2); Reverse(a,0,-1); end.","begin var a:=Arr(1,2); Reverse(a,1,2147483647); end.","begin var a:=Arr(1,2); a.Swap(0,2); end."}) runtime_error(source,"E_BOUNDS");
    for (const auto source:{"begin var s:string:='abc'; Reverse(s,0,0); end.","begin var s:string:='abc'; Reverse(s,2,-1); end.","begin var s:string:='abc'; Reverse(s,-2147483648,0); end."}) runtime_error(source,"E_RANGE");
    runtime_error("begin var l:=new List<integer>; l.Add(1); foreach var x in l do Reverse(l,1,0); end.","E_MODIFIED");
    runtime_error("begin var l:=new List<integer>; l.Add(1); foreach var x in l do Swap(l[0],l[0]); end.","E_MODIFIED");
    runtime_error("begin var l:=new List<integer>; l.Add(1); l.Add(2); foreach var x in l do Shuffle(l); end.","E_MODIFIED");
    runtime_error("begin var l:=new List<string>; l.Add('ab'); foreach var x in l do Reverse(l[0]); end.","E_MODIFIED");
    for (const auto source:{"begin Reverse('abc'); end.","begin var a:=1; var b:int64:=2; Swap(a,b); end.","begin var a:=1; Swap(a,2); end.","begin for var i:=1 to 3 do Swap(i,i); end.","begin var s:string:='abc'; foreach var c in s do Reverse(c); end.","begin Shuffle('abc'); end.","begin var a:=Arr(1); Shuffle(a,1); end.","begin var a:=Arr(1); Reverse(a,1.5,0); end.","begin var a:=Arr(1); var b:=Reverse(a); end."}) compile_error(source,"E_TYPE");
    auto program=abc::compile("begin var a:=Arr(1); Reverse(a); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::sequence_mutate) instruction.operand=999;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin var s:string:='abc'; Reverse(s); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::sequence_mutate) instruction.operand=static_cast<std::size_t>(abc::SequenceMutation::shuffle);
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin var a:=1; var b:=2; Swap(a,b); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::swap_values) instruction.type=abc::Type::int64;
    error([&]{abc::verify(program);},"E_BYTECODE");
    abc::ExecutionOptions options; std::size_t polls=0;
    options.cancelled=[&]{return ++polls>8;};
    error([&]{(void)run("begin var a:=new integer[2000]; Reverse(a); end.","",options);},"E_CANCELLED");
}

void print_extensions_library() {
    result("begin True.Println;False.Print;Writeln;[1,2].Println;[].Println&<integer>();end.","True\nFalse \n1 2\n\n");

#ifdef _WIN32
    const std::string nl="\r\n";
#else
    const std::string nl="\n";
#endif
    result("begin var a:=1.Print;var b:=2.Println;Writeln(a,' ',b);PrintDelimDefault:='|';'abc'.Print;True.Println;var s:string:=nil;Writeln(s.Print=nil);s.Println;end.","1 2\n1 2\nabc|True\nnil|True\nnil\n");
    result("begin Writeln(int64(9223372036854775807).Print);end.","9223372036854775807 9223372036854775807\n");
    for(const auto scalar:{"byte","shortint","smallint","word","longword","uint64","single"})for(const auto name:{"Print","Println"})
        compile_error("begin var value:"+std::string(scalar)+";var result:=value."+name+";end.","E_TYPE");
    result("begin var s:=Seq(1,2,3);var same:=s.Print('|');Writeln;Writeln(same=s,' ',same.Sum);s.Println;Seq('a','b').Println;Arr('x','y').Print;Writeln;end.","1|2|3\nTrue 6\n1 2 3\nab\nxy\n");
    result("begin var s:=new HashSet<integer>(Arr(1,2,3));var q:=s.Println;Writeln(q.Count);var a:=[3,1,2];a.Println('|');a.PrintLines;Writeln(a);end.","1 2 3\n3\n3|1|2\n3"+nl+"1"+nl+"2\n{3,1,2}\n");
    result("begin Seq(1,2).Print(nil);Writeln;var empty:=new integer[0];empty.Print;empty.Println;empty.PrintLines;PrintDelimDefault:=nil;Seq(4,5).Println;6.Print;end.","1nil2\n\n\n4nil5\n6nil");
    result("begin PrintDelimDefault:='|';var s:=SeqGen(3,i->begin PrintDelimDefault:=',';Result:=i;end);s.Println;s.Println;end.","0|1|2\n0,1,2\n");
    result("function F(x:integer):string:=IntToStr(x*10);begin var s:=Seq(1,2);var r:=s.PrintLines(F);Writeln(r=s,' ',r.First);var map:integer->integer:=x->x+1;s.PrintLines(map);s.PrintLines&<integer,real>(x->x+1);end.","10"+nl+"20\nTrue 1\n2"+nl+"3\n2"+nl+"3\n");
    result("begin PrintLines(Arr(1,2));PABCSystem.PrintLines(Seq(3,4),x->x*2);PABCSystem.Print&<integer>(Arr(7,8),'|');Writeln;Println&<integer>(Seq(9,10));'ab'.Println&<char>();end.","1"+nl+"2\n6"+nl+"8\n7|8\n9 10\nab\n");
    result("function PrintLines(s:sequence of integer):integer:=42;begin Writeln(PrintLines(Seq(1,2)));PABCSystem.PrintLines(Seq(3));end.","42\n3\n");
    result("begin var t:=Rec(1,'abc');t.Print;t.Println;t.Print&<integer,string>();Println&<integer,string>(t);end.","(1,abc) (1,abc)\n(1,abc) (1,abc)\n");
    result("begin var m:=new integer[2,2]((1,20),(300,4));var r:=m.Print;Writeln(r=m);m.Println(2);PrintMatrixWithFormat:=False;PrintDelimDefault:='|';m.Print(-1);PABCSystem.PrintMatrixWithFormat:=True;Writeln(PrintMatrixWithFormat);end.","   1  20\n 300   4\nTrue\n 120\n300 4\n1|20|\n300|4|\nTrue\n");
    result("begin var m:=new real[2,2]((1.5,20.26),(-300.5,4.0));m.Print(2,1);var r:=m.Println(2,-1);Writeln(r=m);m.Print&<real>(4);PrintMatrixWithFormat:=False;m.Print(-1,-2147483648);end.","    1.5 20.3\n -300.5  4.0\n    1.5 20.3\n -300.5  4.0\nTrue\n 1.520.26\n-300.5   4\n1.5 20.26 \n-300.5 4 \n");
    result("begin var a:=new integer[0,2];a.Print(-1);var b:=new real[0,2];b.Print(-1,-2147483648);var c:=new real[2,0];c.Println;end.","\n\n");
    result("begin var m:=new integer[1,1]((7));Print&<integer>(m,3);end.","  7\n");
    for(const auto source:{"begin var s:sequence of integer;s.Println;end.","begin var s:HashSet<integer>;s.Println;end.","begin var m:array[,] of integer;m.Print;end.","begin PrintLines&<integer>(nil);end."})runtime_error(source,"E_NIL");
    for(const auto source:{"begin var f:integer->string;Seq(1).PrintLines(f);end.","begin Seq(1).PrintLines&<integer,string>(nil);end.","begin var s:sequence of integer;s.PrintLines(x->x);end."})runtime_error(source,"E_ARGUMENT");
    runtime_error("begin new integer[1,1].Print(-1);end.","E_RANGE");
    for(const auto source:{"begin Writeln('NEVER');Seq(1).Print(2);end.","begin var a:array of integer:=Arr(1).Println;end.","begin var t:=Rec(1,2);var x:=t.Print;end.","begin Seq(1).PrintLines((x,i)->x+i);end.","begin Seq(1).PrintLines(x->begin Writeln(x);end);end.","begin PrintMatrixWithFormat:=1;end.","begin Arr(1).Print&<string>();end.","begin Seq(1).PrintLines&<integer>(x->x);end."})compile_error(source,"E_TYPE");
    {
        const auto p=abc::compile("begin SeqGen(3,i->(if i=2 then 1 div 0 else i+1)).Println('|');end.");std::istringstream in;std::ostringstream out;error([&]{abc::execute(p,in,out);},"E_DIV_ZERO");require(out.str()=="1|2","Late sequence failure preserves already printed items without an extra delimiter or newline");
        auto limit=abc::compile("begin Seq(10,20).Println('|');end.");std::ostringstream bounded;abc::ExecutionOptions options;options.output_limit=3;error([&]{abc::execute(limit,in,bounded,options);},"E_LIMIT");require(bounded.str()=="10|","Output limit preserves the completed streaming prefix");
        options.output_limit=2'000'000;const auto text=run("begin SeqGen(3,i->'x'*400000).Print;end.","",options);require(text.size()==1'200'002 && std::count(text.begin(),text.end(),'x')==1'200'000,"Sequence Print streams past the single-string limit without joining the result");
    }
    {
        auto p=abc::compile("begin 1.Print;Seq(1).Println;Seq(1).PrintLines(x->x+1);new integer[1,1].Print;end.");
        for(unsigned mode=0;mode<4;++mode){auto bad=p;for(auto& op:bad.code)if(op.op==abc::Op::print_call){if(mode==0)op.operand=255;if(mode==1)op.type=abc::Type::boolean;if(mode==2)op.operand|=static_cast<std::size_t>(abc::Type::real)<<8U;if(mode==3 && (op.operand&255U)==static_cast<std::size_t>(abc::PrintMethod::sequence_map_lines))op.operand=(static_cast<std::size_t>(abc::Type::integer)<<8U)|(op.operand&255U);}error([&]{abc::verify(bad);},"E_BYTECODE");}
        p=abc::compile("begin PrintMatrixWithFormat:=False;new integer[1,1].Print;end.");p.print_matrix_format=p.locals.size();error([&]{abc::verify(p);},"E_BYTECODE");
    }
    {
        const auto path=std::filesystem::temp_directory_path()/"abc-native-print-lines-test.txt";const auto file="'"+path.generic_string()+"'";
        result("begin WriteAllText("+file+",'one'+NewLine+'two');ReadLines("+file+").Println('|');Writeln(DeleteFile("+file+"));end.","one|two\nTrue\n");std::filesystem::remove(path);
    }
}

void include_exclude_library() {
    result("begin var s:set of integer;Include(s,1);Include(s,2);Include(s,1);Exclude(s,9);PABCSystem.Exclude(s,1);Writeln(s);Include&<integer>(s,3);PABCSystem.Exclude&<integer>(s,2);Writeln(s);end.","{2}\n{3}\n");
    result("var s:NewSet<integer>;function Right:integer;begin s:=[9];Result:=2;end;begin s:=[1];var old:=s.hs;Include(s,Right);Writeln(old,' ',s);s:=[1];old:=s.hs;Exclude(s,Right);Writeln(old,' ',s);end.","{1} {9,2}\n{1} {9}\n");
    result("type C=class public s:NewSet<string>;end;begin var c:=new C;Include(c.s,nil);Include(c.s,'abc');Writeln(c.s);var a:=new NewSet<integer>[1];Include(a[0],7);Writeln(a[0]);end.","{nil,abc}\n{7}\n");
    result("begin var s:=new NewSet<integer->integer>;Include(s,x->x+1);var f:=s.First;Writeln(f(4));Exclude(s,f);Writeln(s.Count);end.","5\n0\n");
    for(const auto type:{"byte","shortint","smallint","word","integer","longword","int64","uint64","real","BigInteger"})result("begin var s:NewSet<"+std::string(type)+">;Include(s,7);Include(s,7);Exclude(s,9);Writeln(s.Count,' ',7 in s);end.","1 True\n");
    for(const auto source:{"begin Include([1],2);end.","begin var h:=new HashSet<integer>;Include(h,1);end.","const s=[1];begin Include(s,2);end.","begin var l:=new List<NewSet<integer>>;l.Add([1]);Include(l[0],2);end.","begin var s:NewSet<integer>;Include(s,'abc');end.","begin var s:NewSet<integer>;Include&<real>(s,1);end.","begin var s:NewSet<integer>;var x:=Include(s,1);end."})compile_error(source,"E_TYPE");
    result("procedure Include(var s:NewSet<integer>;x:integer);begin s:=[42];end;begin var s:NewSet<integer>;Include(s,1);Writeln(s);PABCSystem.Include(s,2);Writeln(s);end.","{42}\n{42,2}\n");
    auto p=abc::compile("begin var s:NewSet<integer>;Include(s,1);Exclude(s,2);end.");for(auto& op:p.code)if(op.op==abc::Op::new_set_call && ((op.operand&127U)==static_cast<std::size_t>(abc::NewSetMethod::include) || (op.operand&127U)==static_cast<std::size_t>(abc::NewSetMethod::exclude)))op.operand&=~128U;error([&]{abc::verify(p);},"E_BYTECODE");
}

void set_literal_library() {
    result("begin var s:=[1];Writeln(s=nil,' ',s<>nil,' ',nil<s,' ',s>=nil,' ',nil>=s);Writeln(s+nil,' ',nil+s,' ',s*nil,' ',nil-s);s:=[];Writeln(s=nil,' ',nil=s);Writeln((EmptySet+nil)=EmptySet);end.","False True True True False\n{1} {1} {} {}\nTrue True\nFalse\n");
    {std::string value="1";for(unsigned i=0;i<100;++i)value="("+value+"+1)";result("begin Writeln("+value+");end.","101\n");}

    result("begin var s:=[1,2,2,3];Writeln(s,' ',s.Count,' ',2 in s,' ',9 not in s);Writeln([1..3,2..4,9],' ',['a'..'d','z'],' ',[False..True]);Writeln([4..2],' ',['z'..'a'],' ',[True..False]);end.","{1,2,3} 3 True True\n{9,1,2,3,4} {z,a,b,c,d} {False,True}\n{} {} {}\n");
    result("var trace:string;function F(x:integer):integer;begin trace+=x;Result:=x;end;begin var s:=[F(1)..F(3),F(9),F(2)..F(4),F(8)];Writeln(trace,' ',s);end.","981324 {9,8,1,2,3,4}\n");
    result("begin Writeln([MaxInt..MaxInt]);Writeln([#65535..#65535].Select(c->Ord(c)).ToArray);Writeln([1.5,2.5,1.5],' ',['abc','def','abc']);var t:=(1,2,[3,4,5]);Writeln(t.Item3=SetOf(3,4,5));end.","{2147483647}\n[65535]\n{1.5,2.5} {abc,def}\nTrue\n");
    result("type E=(A=1,B=2);begin Writeln([A..default(E)].Count);end.","0\n");
    runtime_error("type E=(A=1,B=2);begin Writeln([default(E)..B]);end.","E_BOUNDS");
    result("type E=(Z=0,P=3,Q=7,N=-1);begin Writeln([Z..N].Select(x->Ord(x)).ToArray,' ',[N..Z].Count);end.","[0,3,7,-1] 0\n");
    result("begin var s:set of integer:=[];Writeln(s.Count,' ',s=[],' ',[]=s,' ',s<>[]);s:=[1,2];Writeln(s>[],' ',[]<s,' ',s<[],' ',[]>s,' ',s>=[],' ',[]<=s,' ',s<=[],' ',[]>=s);s:=[];Writeln(s>=[],' ',[]<=s,' ',s<=[],' ',[]>=s);end.","0 True True False\nTrue True False False True True False False\nTrue True False False\n");
    result("begin var e:=EmptySet;var other:=new EmptyCollection;Writeln(e=[],' ',e=PABCSystem.EmptySet(),' ',other=e,' ',([]+[])=[],' ',([]-[])=[],' ',([]*[])=[],' ',e.ToString);var s:=e.ToSet&<integer>();Writeln(s,' ',s.Count);end.","True True False False False False {}\n{} 0\n");
    result("begin var a:=[1,2];Writeln(a+[],' ',[]+a,' ',a-[],' ',[]-a,' ',a*[],' ',[]*a);var h:HashSet<integer>:=(a+[]).hs;h.Add(9);Writeln(a,' ',h);a+=[];a-=[];Writeln(a);a*=[];Writeln(a);end.","{1,2} {1,2} {1,2} {} {} {}\n{1,2} {1,2,9}\n{1,2}\n{}\n");
    result("begin var a:=Arr(1,2,2);Writeln(a+[],' ',[]+a,' ',a-[],' ',[]-a,' ',a*[],' ',[]*a);var n:array of integer;Writeln([]-n,' ',n*[],' ',[]*n);end.","{1,2} {1,2} {1,2} {} {} {}\n{} {} {}\n");
    result("var a:array of integer;function Empty:EmptyCollection;begin a[0]:=9;Result:=EmptySet;end;begin a:=Arr(1);Writeln(a+Empty);end.","{9}\n");
    result("uses Collections;begin var a:array of integer:=[];var l:List<string>:=[];var h:HashSet<integer>:=[];var seq:sequence of integer:=[];Writeln(a.Length,' ',l.Count,' ',h.Count,' ',seq.Count);Writeln(a=nil,' ',l=nil,' ',h=nil);end.","0 0 0 0\nFalse False False\n");
    result("begin var e:EmptyCollection;var a:NewSet<integer>:=e;var h:HashSet<integer>:=e;Writeln(a,' ',h,' ',1 in [],' ',1 not in []);end.","{} {} False True\n");
    result("begin Writeln(SetOf&<integer>(),' ',SetOf&<string>(nil,'abc'),' ',PABCSystem.SetOf&<integer>(Arr(2,1,2)));Writeln(Range(1,3).ToSet,' ',Arr(2,1,2).ToHashSet,' ','aba'.ToSet);var s:=[1,2,3,4];s.Remove(2);var h:=s.hs.ToHashSet;h.Add(5);var t:=s.ToSet;t.Add(5);Writeln(h,' ',t);end.","{} {nil,abc} {2,1}\n{1,2,3} {2,1} {a,b}\n{1,5,3,4} {1,3,4,5}\n");
    result("const c:set of integer=[1..3,9];empty:set of char=[];begin var s:=c;s+=4;Writeln(c,' ',s,' ',empty);end.","{9,1,2,3} {9,1,2,3,4} {}\n");
    for(const auto source:{"uses Collections;begin var s:Stack<integer>:=[];end.","uses Collections;begin var q:Queue<integer>:=[];end.","begin var s:=[];end.","const s=[];begin end.","begin Writeln([nil]);end.","begin Writeln([1.5..3.5]);end.","begin Writeln(['abc'..'def']);end.","begin Writeln([1..3,1.5]);end.","begin Writeln([True..2]);end.","begin Writeln(EmptySet(1));end.","const c=[1,2];begin c:=[3];end.","var n:=1;const c=[n];begin end."})compile_error(source,"E_TYPE");
    runtime_error("begin var a:array of integer;Writeln(a+[]);end.","E_NIL");runtime_error("begin var e:EmptyCollection;Writeln(e.ToString);end.","E_NIL");runtime_error("begin var e:EmptyCollection;Writeln(e.ToSet&<integer>());end.","E_NIL");runtime_error("begin var a:sequence of integer;Writeln(a.ToSet);end.","E_NIL");
    {
        auto p=abc::compile("begin var s:set of integer:=[];Writeln([1..2],s=[]);end.");
        for(unsigned mode=0;mode<3;++mode){auto bad=p;for(auto& op:bad.code)if(op.op==abc::Op::empty_call){if(mode==0)op.operand=99;if(mode==1)op.type=abc::Type::integer;if(mode==2)op.operand=static_cast<std::size_t>(abc::EmptyMethod::to_string);}error([&]{abc::verify(bad);},"E_BYTECODE");}
        for(unsigned mode=0;mode<3;++mode){auto bad=p;for(auto& t:bad.types)if(t.kind==abc::CompoundKind::empty_collection){if(mode==0)t.element=abc::Type::integer;if(mode==1)t.key=abc::Type::string;if(mode==2)t.fields.push_back({"bad",abc::Type::integer});}error([&]{abc::verify(bad);},"E_BYTECODE");}
        auto bad=abc::compile("begin Writeln(SetOf('abc'));end.");for(auto& op:bad.code)if(op.op==abc::Op::new_set_call)op.operand=static_cast<std::size_t>(abc::NewSetMethod::literal_ranges);error([&]{abc::verify(bad);},"E_BYTECODE");
        abc::ExecutionOptions options;options.instruction_limit=500;error([&]{(void)run("begin Writeln([1..MaxInt]);end.","",options);},"E_LIMIT");
    }
}

void new_set_library() {
    result("type R=record s:NewSet<integer>;end;begin var a:R;a.s:=SetOf(1);var b:=a;b.s.Add(2);Writeln(a.s,' ',b.s);b.s:=SetOf(9);Writeln(a.s,' ',b.s);end.","{1,2} {1,2}\n{1,2} {9}\n");
    result("begin var s:=SetOf(1);var l:=new List<NewSet<integer>>;l.Add(s);l[0].Add(2);Writeln(s,' ',l[0]);var t:=SetOf(9);l[0]:=t;l[0].Add(10);Writeln(t,' ',l[0]);var a:=new NewSet<integer>[1];a[0]:=s;var b:=a.Copy;b[0].Add(3);Writeln(a[0],' ',b[0],' ',s);end.","{1,2} {1,2}\n{9,10} {9,10}\n{1,2,3} {1,2,3} {1,2}\n");
    result("var l:List<NewSet<integer>>;function Right:integer;begin l[0]:=SetOf(9);Result:=2;end;begin var s:=SetOf(1);l:=new List<NewSet<integer>>;l.Add(s);l[0].Add(Right);Writeln(s,' ',l[0]);end.","{1,2} {9}\n");
    result("begin var s:=SetOf(1,2);s*=s;Writeln(s);s+=s;Writeln(s);s-=s;Writeln(s);end.","{1,2}\n{1,2}\n{}\n");
    result("begin var s:=default(NewSet<integer>);s._hs:=nil;Writeln(s._hs=nil);var h:=s.ToHashSet;Writeln(s._hs=nil,' ',h.Count);var q:sequence of integer:=s;Writeln(q.Count,' ',s._hs=nil);Writeln(s.Count,' ',s._hs=nil);end.","True\nTrue 0\n0 True\n0 False\n");
    for(const auto type:{"byte","shortint","smallint","word","integer","longword","int64","uint64","real","BigInteger"})result("begin var s:=new NewSet<"+std::string(type)+">(7);s+=7;Writeln(s.Count,' ',7 in s);end.","1 True\n");
    result("type E=(A,B);begin var s:=SetOf(B,A,B);Writeln(s,' ',B in s);var text:=new string[2];text[0]:=nil;text[1]:='';var t:NewSet<string>:=text;Writeln(t.Count,' ',nil in t,' ','' in t);end.","{B,A} True\n2 True True\n");
    runtime_error("begin var s:HashSet<integer>;var t:NewSet<integer>:=s;end.","E_NIL");
    runtime_error("begin var a:array of integer;var s:NewSet<integer>:=a;end.","E_NIL");
    {
        const auto p=abc::compile("begin var s:NewSet<integer>;end.");const auto it=std::find_if(p.types.begin(),p.types.end(),[](const auto& t){return t.kind==abc::CompoundKind::new_set;});const auto owner=static_cast<abc::Type>(64+std::distance(p.types.begin(),it));
        abc::Values values{p,100};auto value=values.zero(owner);const std::array<abc::Value,2> args{value,std::int32_t{1}};abc::ExecutionOptions options;options.cancelled=[] {return true;};error([&]{(void)abc::new_set_invoke(values,owner,abc::NewSetMethod::add,false,args,options);},"E_CANCELLED");require(abc::new_set_hash(values,std::get<abc::NewSetValue>(value))->count==0,"Canceled NewSet insertion preserves the set");
        abc::Values limited{p,0};error([&]{(void)limited.zero(owner);},"E_LIMIT");
    }
    result("begin var s:NewSet<integer>;Writeln(s,' ',s.Count,' ',s.Add(1),' ',s.Add(1),' ',s.Contains(1),' ',s.Remove(9));s+=2;s+=SetOf(2,3);s-=1;s-=SetOf(3);Writeln(s);s*=SetOf(2,9);s.AddRange(Seq(4,5));Writeln(s.ToString,' ',s.Count());end.","{1} 0 True False True False\n{2}\n{5,2,4} 3\n");
    result("begin var a:=SetOf(1,2,3);var b:=SetOf(3,4);Writeln(a+b,' ',a-b,' ',a*b);Writeln(a=SetOf(3,2,1),' ',a<>b,' ',a<a+b,' ',a<=a,' ',a+b>a,' ',a>=a,' ',2 in a,' ',9 not in a);Writeln(a,' ',b);end.","{1,2,3,4} {1,2} {3}\nTrue True True True True True True True\n{1,2,3} {3,4}\n");
    result("begin var a:=SetOf(1,2);var b:=a;b.Add(3);var c:NewSet<integer>;c:=a;c.Remove(1);Writeln(a,' ',b,' ',c);a:=a;a.Add(4);Writeln(a);end.","{1,2} {1,2,3} {2}\n{1,2,4}\n");
    result("procedure Add(s:NewSet<integer>);begin s+=2;s:=SetOf(9);s+=10;end;procedure Replace(var s:NewSet<integer>);begin s:=SetOf(7);end;function Make:NewSet<integer>;begin Result+=4;end;begin var s:=SetOf(1);Add(s);Writeln(s);Replace(s);Writeln(s,' ',Make);end.","{1,2}\n{7} {4}\n");
    result("var s:NewSet<integer>;function Right:integer;begin s:=SetOf(9);Result:=2;end;begin s:=SetOf(1);var old:=s.hs;s+=Right;Writeln(old,' ',s);s:=SetOf(1);old:=s.hs;s.Add(Right);Writeln(old,' ',s);end.","{1,2} {9}\n{1} {9,2}\n");
    result("begin var s:=new NewSet<integer>(1,2,3,4);s.Remove(2);var a:=s;var b:=s.Clone;var c:HashSet<integer>:=s;var d:NewSet<integer>:=s.hs;a.Add(5);b.Add(5);c.Add(5);d.Add(5);Writeln(s,' ',a,' ',b,' ',c,' ',d);end.","{1,3,4} {1,5,3,4} {1,3,4,5} {1,3,4,5} {1,3,4,5}\n");
    result("begin var s:set of integer:=Arr(1,2,2);var a:HashSet<integer>:=Arr(3,3,4);var t:NewSet<integer>:=a;a.Add(5);Writeln(s,' ',a,' ',t,' ',s+Arr(7),' ',Arr(8)+s);Writeln(PABCSystem.SetOf('a','b','a'));end.","{1,2} {3,4,5} {3,4} {1,2,7} {8,1,2}\n{a,b}\n");
    result("begin var s:=SetOf(1);s._hs:=nil;Writeln(s._hs=nil);Writeln(s.Count,' ',s._hs=nil);s.hs.Add(2);Writeln(s);end.","True\n0 False\n{2}\n");
    result("var s:NewSet<integer>;procedure Alias(var h:HashSet<integer>);begin s:=SetOf(9);h.Add(2);end;begin s:=SetOf(1);Alias(s._hs);Writeln(s);end.","{9,2}\n");
    result("type Box=class public s:NewSet<integer>;property Value:NewSet<integer> read s write s;end;begin var b:=new Box;b.s:=SetOf(1);b.Value+=SetOf(2);Writeln(b.Value);var a:=new NewSet<integer>[1];a[0]:=b.s;a[0].Add(3);Writeln(b.s,' ',a[0]);end.","{1,2}\n{1,2} {1,2,3}\n");
    result("begin var s:=SetOf(1,2,3);Writeln(s.Where(x->x>1).Select(x->x*2).ToArray,' ',s.Reverse.ToArray,' ',s.Sum);var l:=new List<integer>(s);Writeln(l,' ',l.Capacity);var total:=0;foreach var x in s do total+=x;Writeln(total);end.","[4,6] [3,2,1] 6\n[1,2,3] 4\n6\n");
    result("begin var a:=SetOf(1);var b:=a;var h:=new HashSet<NewSet<integer>>;h.Add(a);Writeln(a in h,' ',b in h,' ',a=b);a.Add(2);Writeln(a in h);end.","True False True\nTrue\n");
    result("begin var s:=SetOf(1,2);foreach var x in s do begin s.Add(x);s.Remove(9);Write(x);end;Writeln;end.","12\n");
    for(const auto source:{"begin var s:=SetOf(1);foreach var x in s do s.Add(2);end.","begin var s:=SetOf(1,2);foreach var x in s do s.Remove(x);end."})runtime_error(source,"E_MODIFIED");
    for(const auto source:{"begin var s:NewSet<integer>:=nil;end.","begin var s:=SetOf(1);s.Add('abc');end.","begin var s:=SetOf(1);s.Count:=2;end.","begin var s:=SetOf(1);s/=s;end.","begin var s:=SetOf(1);s._hs();end.","begin var s:NewSet<integer>:=SetOf('a');end."})compile_error(source,"E_TYPE");
    {
        auto p=abc::compile("begin var s:=SetOf(1);s.Add(2);s:=s.Clone;end.");
        for(unsigned mode=0;mode<4;++mode){auto bad=p;for(auto& op:bad.code)if(op.op==abc::Op::new_set_call){if(mode==0)op.operand=127;if(mode==1)op.type=abc::Type::integer;if(mode==2)op.operand|=256U;if(mode==3)op.operand^=128U;}error([&]{abc::verify(bad);},"E_BYTECODE");}
        for(unsigned mode=0;mode<3;++mode){auto bad=p;for(auto& t:bad.types)if(t.kind==abc::CompoundKind::new_set){if(mode==0)t.key=abc::Type::integer;if(mode==1)t.fields.clear();if(mode==2)t.fields[0].type=abc::Type::string;}error([&]{abc::verify(bad);},"E_BYTECODE");}
    }
}

void hash_set_library() {
    {
        const auto p=abc::compile("begin var s:HashSet<integer>;end.");const auto owner=static_cast<abc::Type>(64+std::distance(p.types.begin(),std::find_if(p.types.begin(),p.types.end(),[](const auto& t){return t.kind==abc::CompoundKind::hash_set;})));const auto seq=abc::type_info(p,owner).key;
        abc::Values values{p,100};const auto set=std::get<std::shared_ptr<abc::Aggregate>>(abc::hash_set_invoke(values,owner,abc::Type::invalid,abc::HashSetMethod::construct,{},{}));auto source=abc::sequence_create(values,seq,set,abc::SequenceProvider::hash_set);auto cursor=abc::sequence_begin(values,source);
        const std::array<abc::Value,1> args{set};(void)abc::hash_set_invoke(values,owner,abc::Type::invalid,abc::HashSetMethod::clear,args,{});error([&]{(void)abc::sequence_resume(values,cursor,0,{});},"E_MODIFIED");
        const std::array<abc::Value,2> add{set,std::int32_t{1}};abc::ExecutionOptions options;options.cancelled=[] {return true;};error([&]{(void)abc::hash_set_invoke(values,owner,abc::Type::invalid,abc::HashSetMethod::add,add,options);},"E_CANCELLED");require(set->count==0,"Canceled HashSet insertion preserves the set");
        abc::Values limited{p,2};limited.list_storage_remaining=3;const auto bounded=std::get<std::shared_ptr<abc::Aggregate>>(abc::hash_set_invoke(limited,owner,abc::Type::invalid,abc::HashSetMethod::construct,{},{}));const std::array<abc::Value,2> first{bounded,std::int32_t{1}},second{bounded,std::int32_t{2}};
        (void)abc::hash_set_invoke(limited,owner,abc::Type::invalid,abc::HashSetMethod::add,first,{});error([&]{(void)abc::hash_set_invoke(limited,owner,abc::Type::invalid,abc::HashSetMethod::add,second,{});},"E_LIMIT");require(bounded->count==1 && bounded->items.size()==1,"Failed HashSet allocation leaves existing elements intact");
    }
    result("begin var s:=new HashSet<integer>;Writeln(s.Count,' ',s.Add(1),' ',s.Add(1),' ',s.Add(2),' ',s.Remove(9),' ',s.Remove(1),' ',s.Count);Writeln(s,' ',2 in s,' ',1 not in s);s.Clear;Writeln(s.Count,' ',s);end.","0 True False True False True 1\n{2} True True\n0 {}\n");
    result("begin var s:=new HashSet<integer>(Arr(1,2,3,4));s.Remove(2);s.Remove(4);s.Add(5);s.Add(6);Writeln(s.ToArray);s:=new HashSet<integer>(Arr(1,2,3,4));s.Remove(2);var c:=new HashSet<integer>(s);c.Add(5);Writeln(c.ToArray);c:=new HashSet<integer>(s.Select(x->x));c.Add(5);Writeln(c.ToArray);s:=new HashSet<integer>(Range(1,20));for var i:=1 to 19 do s.Remove(i);c:=new HashSet<integer>(s);c.Add(99);Writeln(c.ToArray);end.","[1,6,3,5]\n[1,5,3,4]\n[1,3,4,5]\n[20,99]\n");
    result("begin var a:=new HashSet<integer>(Arr(1,2,3));var b:=new HashSet<integer>(Arr(3,4));Writeln(a+b,' ',a-b,' ',a*b,' ',a+4,' ',a-2);Writeln(a=new HashSet<integer>(Arr(3,1,2,2)),' ',a<>b,' ',a<a+b,' ',a<=a,' ',a+b>a,' ',a>=a);Writeln(a,' ',b);end.","{1,2,3,4} {1,2} {3} {1,2,3,4} {1,3}\nTrue True True True True True\n{1,2,3} {3,4}\n");
    result("begin var s:=new HashSet<integer>(Arr(1));var alias1:=s;s+=2;s+=Seq(2,3,4);s-=3;s-=Arr(1,9);Writeln(s,' ',alias1);s.UnionWith(Arr(1,2));s.IntersectWith(Seq(1,2,2));Writeln(s);s.ExceptWith(s.AsEnumerable);Writeln(s);s.UnionWith(Arr(1,2,3));s.SymmetricExceptWith(Arr(2,2,4,4));Writeln(s);s.SymmetricExceptWith(s);Writeln(s);end.","{2,4} {2,4}\n{1,2}\n{}\n{1,3,4}\n{}\n");
    result("begin var a:HashSet<integer>;var b:HashSet<integer>;var c:=new HashSet<integer>;Writeln(a=b,' ',a=nil,' ',nil=b,' ',a<>c,' ',c<>nil,' ',c=new HashSet<integer>);end.","True True True True True True\n");
    for(const auto type:{"byte","shortint","smallint","word","integer","longword","int64","uint64","real","BigInteger"})result("begin var a:=new HashSet<"+std::string(type)+">;a.Add(7);a.Add(7);Writeln(a.Count,' ',7 in a,' ',8 not in a);end.","1 True True\n");
    result("type E=(A,B);begin var e:=new HashSet<E>;e.Add(B);e.Add(A);e.Add(B);Writeln(e,' ',e.Contains(A));var s:=new HashSet<string>(Arr('é','é'));s.Add(nil);s.Add('');Writeln(s.Count,' ',nil in s,' ',s.Contains('É'));var r:=new HashSet<real>;r.Add(0.0);r.Add(-0.0);Writeln(r.Count);end.","{B,A} True\n4 True False\n1\n");
    result("type R=record x:integer;s:string;end;begin var r:R;r.x:=1;var set1:=new HashSet<R>;set1.Add(r);r.x:=2;Writeln(set1.Contains(r));r.x:=1;Writeln(set1.Contains(r),' ',set1.Count);var copy1:=set1.First;copy1.x:=9;Writeln(set1.First.x);end.","False\nTrue 1\n1\n");
    result("type C=class public x:integer;end;begin var a:=new C;var b:=new C;var set1:=new HashSet<C>;Writeln(set1.Add(a),' ',set1.Add(a),' ',set1.Contains(b));var x:=Arr(1);var y:=Arr(1);var refs:=new HashSet<array of integer>;refs.Add(x);x[0]:=9;Writeln(refs.Contains(x),' ',refs.Contains(y),' ',refs);end.","True False False\nTrue False {[9]}\n");
    result("function F(x:integer):integer:=x+1;begin var s:=new HashSet<integer->integer>;s.Add(F);var f2:=s.First;Writeln(F in s,' ',s.Add(F),' ',f2(3));var a:=new HashSet<integer>(Arr(1));var b:=new HashSet<integer>(Arr(1));var sets:=new HashSet<HashSet<integer>>;sets.Add(a);Writeln(a in sets,' ',b not in sets,' ',a=b);end.","True False 4\nTrue True True\n");
    result("begin var s:=new HashSet<integer>(Arr(1,2,3));Writeln(s.Where(x->x>1).Select(x->x*2).ToArray,' ',s.Reverse.ToArray);Writeln(s.Sum,' ',s.Count,' ',s.AsEnumerable.Count);var l:=new List<integer>(s);Writeln(l,' ',l.Capacity,' ',Lst(s.AsEnumerable));var total:=0;foreach var x in s do total+=x;Writeln(total);end.","[4,6] [3,2,1]\n6 3 3\n[1,2,3] 3 [1,2,3]\n6\n");
    result("begin var s:=new HashSet<integer>(Arr(1));var nested:=Lst(s);s.Add(2);Writeln(nested.Count,' ',nested[0].Count);end.","1 2\n");
    result("begin var a:=new HashSet<integer>(Arr(1,2));Writeln(a.IsSubsetOf(Seq(1,1,2,3)),' ',a.IsProperSubsetOf(Arr(1,2,3)),' ',a.IsSupersetOf(Seq(1,1)),' ',a.IsProperSupersetOf(Arr(1)),' ',a.SetEquals(Arr(2,1,1)),' ',a.Overlaps(Seq(9,2)));end.","True True True True True True\n");
    result("begin var empty:=new HashSet<integer>;var calls:=0;var s:=SeqGen(3,i->begin Inc(calls);Result:=i;end);Writeln(empty.IsSubsetOf(s),' ',calls);calls:=0;Writeln(empty.IsProperSubsetOf(s),' ',calls);calls:=0;Writeln(empty.IsSupersetOf(s),' ',calls);calls:=0;Writeln(empty.IsProperSupersetOf(s),' ',calls);calls:=0;Writeln(empty.Overlaps(s),' ',calls);calls:=0;Writeln(empty.SetEquals(s),' ',calls);end.","True 0\nTrue 1\nFalse 1\nFalse 0\nFalse 0\nFalse 1\n");
    result("var s:HashSet<integer>;function Right:integer;begin s:=new HashSet<integer>(Arr(9));Result:=2;end;begin s:=new HashSet<integer>(Arr(1));var old:=s;s+=Right;Writeln(old,' ',s);s:=new HashSet<integer>(Arr(1));old:=s;s.Add(Right);Writeln(old,' ',s);end.","{1} {9,2}\n{1,2} {9}\n");
    result("type C=class public s:HashSet<integer>;property Items:HashSet<integer> read s write s;end;begin var c:=new C;c.s:=new HashSet<integer>(Arr(1));var old:=c.s;c.Items+=2;Writeln(old,' ',c.s);c.Items*=new HashSet<integer>(Arr(2));Writeln(c.s);end.","{1} {1,2}\n{2}\n");
    result("begin var s:=new HashSet<integer>(Arr(1,2));foreach var x in s do begin s.Add(x);s.Remove(99);Write(x);end;Writeln;end.","12\n");
    for(const auto source:{"begin var s:=new HashSet<integer>(Arr(1));foreach var x in s do s.Add(9);end.","begin var s:=new HashSet<integer>(Arr(1,2));foreach var x in s do s.Remove(x);end.","begin var s:=new HashSet<integer>(Arr(1));foreach var x in s do s.Clear;end.","begin var s:=new HashSet<integer>(Arr(1,2));s.ExceptWith(s.Where(x->True));end."})runtime_error(source,"E_MODIFIED");
    for(const auto source:{"begin var s:HashSet<integer>;s.Add(1);end.","begin var s:HashSet<integer>;s+=1;end.","begin var s:sequence of integer;var a:=new HashSet<integer>(s);end.","begin var s:=new HashSet<integer>;var other:sequence of integer;s.UnionWith(other);end.","begin var a:HashSet<integer>;var b:=new HashSet<integer>;Writeln(a+b);end.","begin var a:=new HashSet<integer>;var b:HashSet<integer>;Writeln(a<b);end."})runtime_error(source,"E_NIL");
    for(const auto source:{"begin var s:=new HashSet<integer>;s.Add('abc');end.","begin var s:=new HashSet<integer>;s.Count:=1;end.","begin var s:=new HashSet<integer>;Writeln(s.Count());end.","begin var s:=new HashSet<integer>;s*=s;end.","begin var s:=new HashSet<integer>(nil);end.","begin var s:=new HashSet<integer>(Arr('a','b'));end.","begin var s:=new HashSet<integer>;s.UnionWith(Arr(1.5));end."})compile_error(source,"E_TYPE");
    {
        auto p=abc::compile("begin var a:=new HashSet<integer>;a.Add(1);a.UnionWith(Seq(2));end.");
        for(unsigned mode=0;mode<3;++mode){auto bad=p;for(auto& op:bad.code)if(op.op==abc::Op::hash_set_call){if(mode==0)op.operand=255;if(mode==1)op.type=abc::Type::integer;if(mode==2)op.operand=(op.operand&255U)|(static_cast<std::size_t>(abc::Type::integer)<<8U);}error([&]{abc::verify(bad);},"E_BYTECODE");}
        p=abc::compile("begin var s:HashSet<integer>;end.");for(auto& op:p.code)if(op.op==abc::Op::make_default && abc::compound(op.type) && abc::type_info(p,op.type).kind==abc::CompoundKind::hash_set)op.operand=1;error([&]{abc::verify(p);},"E_BYTECODE");
        p=abc::compile("begin var s:HashSet<integer>;end.");
        for(unsigned mode=0;mode<2;++mode){auto bad=p;for(auto& type:bad.types)if(type.kind==abc::CompoundKind::hash_set){if(mode==0)type.key=abc::Type::integer;else type.fields.push_back({"bad",abc::Type::integer});}error([&]{abc::verify(bad);},"E_BYTECODE");}
    }
}

void hash_set_extra_library() {
    result("begin var s:=new HashSet<integer>(Arr(1,2,3,4));s.Remove(2);var a:=Arr(9,9,9,9,9);s.CopyTo(a,1,4);Writeln(a);s.CopyTo(a);Writeln(a);s.CopyTo(a,2);Writeln(a);s.CopyTo(a,5,0);end.","[9,1,3,4,9]\n[1,3,4,4,9]\n[1,3,1,3,4]\n");
    result("begin var s:=new HashSet<integer>(Arr(1,2,3,4));s.Remove(2);s.TrimExcess; s.Add(5);Writeln(s.ToArray);var e:=new HashSet<integer>;e.TrimExcess();e.Add(9);Writeln(e);end.","[1,3,4,5]\n{9}\n");
    result("begin var s:=new HashSet<integer>(Arr(1,2,3,4));s.Remove(2);foreach var x in s do begin Write(x);if x=3 then s.TrimExcess;end;Writeln;end.","13\n");
    result("begin var s:=new HashSet<integer>(Arr(1,2,3));var seen:=new List<integer>;Writeln(s.RemoveWhere(x->begin seen.Add(x);if x=1 then s.Add(4);Result:=x mod 2=0;end));Writeln(seen,' ',s);end.","2\n[1,2,3,4] {1,3}\n");
    result("begin var s:=new HashSet<integer>(Arr(1,2));Writeln(s.RemoveWhere(x->begin s.Remove(x);Result:=True;end),' ',s.Count);end.","0 0\n");
    result("begin var s:=new HashSet<integer>(Arr(1,2,3));Writeln(s.RemoveWhere(x->begin s.Clear;Result:=True;end),' ',s.Count);end.","0 0\n");
    result("begin var s:=new HashSet<integer>(Arr(1,2,3,4));s.Remove(2);var seen:='';Writeln(s.RemoveWhere(x->begin seen+=x;if x=1 then s.TrimExcess;Result:=False;end),' ',seen,' ',s);end.","0 134 {1,3,4}\n");
    result("function Even(x:integer):boolean:=x mod 2=0;begin var s:=new HashSet<integer>(Range(1,5));var p:integer->boolean:=Even;Writeln(s.RemoveWhere(p),' ',s);foreach var x in s do s.RemoveWhere(y->False);Writeln(s);end.","2 {1,3,5}\n{1,3,5}\n");
    result("begin var h:=new HashSet<integer>(Arr(1,2));var x:=2;Writeln(h.TryGetValue(x,x),' ',x);Writeln(h.TryGetValue(9,x),' ',x);var a:=Arr(99);Writeln(h.TryGetValue(1,a[0]),' ',a);end.","True 2\nFalse 0\nTrue [1]\n");
    result("begin var h:=new HashSet<string>;h.Add(nil);var x:='abc';Writeln(h.TryGetValue(nil,x),' ',x=nil);Writeln(h.TryGetValue('missing',x),' ',x=nil);end.","True True\nFalse True\n");
    result("type R=record n:integer;s:string;end;begin var h:=new HashSet<R>;var r:R;r.n:=1;r.s:='abc';h.Add(r);var out1:R;Writeln(h.TryGetValue(r,out1),' ',out1.n,' ',out1.s);out1.n:=9;Writeln(h.First.n);r.n:=2;Writeln(h.TryGetValue(r,out1),' ',out1.n,' ',out1.s=nil);end.","True 1 abc\n1\nFalse 0 True\n");
    result("type R=record n:integer;a:array of integer;end;begin var r:R;r.n:=1;r.a:=Arr(2);var h:=new HashSet<R>;h.Add(r);var a:=new R[1];h.CopyTo(a);a[0].n:=9;a[0].a[0]:=8;Writeln(h.First.n,' ',h.First.a[0]);end.","1 8\n");
    result("begin var h:=new HashSet<NewSet<integer>>;var s:=SetOf(1);h.Add(s);var a:=new NewSet<integer>[1];h.CopyTo(a);a[0].Add(2);var x:NewSet<integer>;Writeln(h.TryGetValue(s,x),' ',x,' ',s);x.Add(3);Writeln(s);Writeln(h.TryGetValue(SetOf(9),x),' ',x._hs=nil);end.","True {1,2} {1,2}\n{1,2,3}\nFalse True\n");
    result("var s:HashSet<integer>;function Right:integer;begin s:=new HashSet<integer>(Arr(9));Result:=1;end;begin s:=new HashSet<integer>(Arr(1,2));var old:=s;var a:=Arr(0,0,0);old.CopyTo(a,Right);Writeln(a,' ',s);s:=old;var x:=0;Writeln(s.TryGetValue(Right,x),' ',x,' ',s);end.","[0,1,2] {9}\nTrue 1 {9}\n");
    result("var s:HashSet<integer>;function Index:integer;begin s.Add(2);Result:=0;end;begin s:=new HashSet<integer>(Arr(1));var a:=Arr(9,9);s.CopyTo(a,Index);Writeln(a);end.","[1,2]\n");
    for(const auto type:{"byte","shortint","smallint","word","integer","longword","int64","uint64","real","BigInteger","boolean","char"}) {
        const auto value=std::string(type)=="boolean" ? "True" : std::string(type)=="char" ? "'a'" : "7";
        result("begin var s:=new HashSet<"+std::string(type)+">;s.Add("+value+");var x:"+type+";Writeln(s.TryGetValue("+value+",x),' ',s.Contains(x));var a:=new "+type+"[1];s.CopyTo(a);Writeln(a[0]=x);end.","True True\nTrue\n");
    }
    for(const auto source:{"begin var h:=new HashSet<integer>;h.CopyTo(Arr(0),-1);end.","begin var h:=new HashSet<integer>;h.CopyTo(Arr(0),0,-1);end.","begin var h:=new HashSet<integer>(Arr(1,2));h.CopyTo(Arr(0));end.","begin var h:=new HashSet<integer>;h.CopyTo(Arr(0),2,0);end."})runtime_error(source,"E_RANGE");
    for(const auto source:{"begin var h:=new HashSet<integer>;h.CopyTo(nil,-1,-1);end.","begin var h:=new HashSet<integer>;h.RemoveWhere(nil);end.","begin var h:HashSet<integer>;var x:=0;h.TryGetValue(1,x);end.","begin var h:HashSet<integer>;h.TrimExcess;end."})runtime_error(source,"E_NIL");
    for(const auto source:{"begin var h:=new HashSet<integer>;h.CopyTo;end.","begin var h:=new HashSet<integer>;h.CopyTo(Arr(1.0));end.","begin var h:=new HashSet<integer>;h.RemoveWhere(x->x);end.","begin var h:=new HashSet<integer>;h.TryGetValue(1,2);end.","begin var h:=new HashSet<integer>;var x:int64;h.TryGetValue(1,x);end.","begin var h:=new HashSet<integer>;var l:=Lst(1);h.TryGetValue(1,l[0]);end.","begin var h:=new HashSet<integer>;h.TrimExcess(1);end."})compile_error(source,"E_TYPE");
    {
        auto p=abc::compile("begin var h:=new HashSet<integer>;h.RemoveWhere(x->False);end.");
        for(auto& op:p.code)if(op.op==abc::Op::hash_set_call && (op.operand&255U)==static_cast<std::size_t>(abc::HashSetMethod::remove_where))op.operand=(op.operand&255U)|(static_cast<std::size_t>(abc::Type::real)<<8U);
        error([&]{abc::verify(p);},"E_BYTECODE");
        p=abc::compile("begin var h:=new HashSet<integer>;var x:=0;h.TryGetValue(1,x);end.");
        for(auto& op:p.code)if(op.op==abc::Op::hash_set_call && (op.operand&255U)==static_cast<std::size_t>(abc::HashSetMethod::try_get_value))op.operand=static_cast<std::size_t>(abc::HashSetMethod::contains)|(static_cast<std::size_t>(abc::Type::invalid)<<8U);
        error([&]{abc::verify(p);},"E_BYTECODE");
    }
    {
        const auto p=abc::compile("begin var h:=new HashSet<integer>;h.CopyTo(new integer[1]);end.");
        const auto owner=static_cast<abc::Type>(64+std::distance(p.types.begin(),std::find_if(p.types.begin(),p.types.end(),[](const auto& t){return t.kind==abc::CompoundKind::hash_set;})));
        abc::Values values{p,100};const auto h=std::get<std::shared_ptr<abc::Aggregate>>(values.zero(owner,true));
        for(int i=1;i<=4;++i){const std::array<abc::Value,2> args{h,std::int32_t{i}};(void)abc::hash_set_invoke(values,owner,abc::Type::invalid,abc::HashSetMethod::add,args,{});}
        const std::array<abc::Value,2> remove{h,std::int32_t{2}};(void)abc::hash_set_invoke(values,owner,abc::Type::invalid,abc::HashSetMethod::remove,remove,{});
        const auto olditems=h->items;const auto version=h->version;const std::array<abc::Value,1> self{h};
        abc::ExecutionOptions cancelled;cancelled.cancelled=[] {return true;};
        error([&]{(void)abc::hash_set_invoke(values,owner,abc::Type::invalid,abc::HashSetMethod::trim_excess,self,cancelled);},"E_CANCELLED");
        require(h->items==olditems && h->version==version,"Canceled trim preserves slots and version");
        values.remaining=1;
        error([&]{(void)abc::hash_set_invoke(values,owner,abc::Type::invalid,abc::HashSetMethod::trim_excess,self,{});},"E_LIMIT");
        require(h->items==olditems && h->version==version,"Failed trim allocation preserves slots and version");
        values.remaining=100;
        (void)abc::hash_set_invoke(values,owner,abc::Type::invalid,abc::HashSetMethod::clear,self,{});
        const auto seq=abc::sequence_create(values,abc::type_info(p,owner).key,h,abc::SequenceProvider::hash_set);const auto cursor=abc::sequence_begin(values,seq);
        (void)abc::hash_set_invoke(values,owner,abc::Type::invalid,abc::HashSetMethod::trim_excess,self,{});
        error([&]{(void)abc::sequence_resume(values,cursor,0,{});},"E_MODIFIED");
    }
    for(const auto entry:{std::pair{"begin var s:=new HashSet<integer>;s.CopyTo(Arr(0),-1,-1);end.","HashSet copy destination index cannot be negative"},std::pair{"begin var s:=new HashSet<integer>;s.CopyTo(Arr(0),0,-1);end.","HashSet copy count cannot be negative"}}){
        try{(void)run(entry.first);require(false,"Expected copy diagnostic");}catch(const abc::Error& caught){require(std::string(caught.what())==entry.second && !caught.russian.empty(),"HashSet copy validation order and bilingual text");}
    }
}

void hash_set_factories_library() {
    result("begin Writeln(HSet(3,1,3,2),' ',HSetInt(1,2,1),' ',HSetStr('one','two','one'));Writeln(HSetInt.Count,' ',HSetStr.Count,' ',PABCSystem.HSetInt().Count,' ',PABCSystem.HSetStr.Count);end.","{3,1,2} {1,2} {one,two}\n0 0 0 0\n");
    result("begin var a:=Arr(3,1,3,2);var h:=HSet(a);a[0]:=9;Writeln(h,' ',a);var n:=0;var seq:=SeqGen(4,i->begin Inc(n);Result:=i mod 2;end);Writeln(HSet(seq),' ',n);end.","{3,1,2} [9,1,3,2]\n{0,1} 4\n");
    result("begin var l:=Lst(1,2);var h:=HSet(l);var flat:=HSet(l.AsEnumerable);l.Add(3);Writeln(h.Count,' ',h.Contains(l),' ',h.First.Count,' ',flat);var s:=HSet(1,2);var nested:=HSet(s);s.Add(3);Writeln(nested.Count,' ',nested.First.Count);end.","1 True 3 {1,2}\n1 3\n");
    result("begin var m:=Matr(1,2,1,2);var h:=HSet(m);Writeln(h.Count,' ',h.Contains(m));var s:=[1,2];var hs:=HSet(s);s.Add(3);Writeln(hs.Count,' ',hs.First.Count,' ',HSet(s.AsEnumerable));end.","1 True\n1 3 {1,2,3}\n");
    result("begin Writeln(HSet&<integer>,' ',PABCSystem.HSet&<string>(),' ',HSet&<byte>(1,2,1));Writeln(HSet&<char>('aba'),' ',HSet('aba'),' ',HSetStr('a'));Writeln(HSet&<integer>(Lst(1,2,1)),' ',HSet&<integer>(SetOf(2,3)));end.","{} {} {1,2}\n{a,b} {aba} {a}\n{1,2} {2,3}\n");
    result("begin var a:=Arr(1,2);var h:=HSet&<array of integer>(a);a[0]:=9;Writeln(h.Count,' ',h.Contains(a),' ',h.First);Writeln(HSet&<integer>(EmptySet),' ',HSetInt(EmptySet),' ',HSetStr(EmptySet));end.","1 True [9,2]\n{} {} {}\n");
    result("begin var h:=HashSet&<integer>([1,2,3]);var a:=HashSet&<integer>(h);a.Add(9);Writeln(h);var b:=HashSet&<integer>(Arr(2,3,2));var n:=HashSet&<integer>(nil);Writeln(b,' ',n=nil);var s:=NewSet&<integer>(b);s.Add(4);Writeln(b,' ',s);Writeln(HashSet&<integer>(EmptySet),' ',NewSet&<integer>(Arr(7,7)));end.","{1,2,3,9}\n{2,3} True\n{2,3} {2,3,4}\n{} {7}\n");
    result("begin var s:=HSet(1,2,3,4);s.Remove(2);var c:=Copy(s);c.Add(5);Writeln(s,' ',c);c:=Copy&<integer>(s);c.Add(6);Writeln(c);c:=PABCSystem.Copy(s);c.Add(7);Writeln(c);var empty:HashSet<integer>;Writeln(Copy(empty)=nil,' ',Copy&<integer>(empty)=nil);Writeln(Copy&<integer>(Lst(1,2)));end.","{1,3,4} {1,5,3,4}\n{1,6,3,4}\n{1,7,3,4}\nTrue True\n[1,2]\n");
    result("begin var s:=HSet(1,2,3,4);s.Remove(2);var c:=HSet(s.AsEnumerable);c.Add(5);var d:=ToHashSet&<integer>(s);d.Add(6);var e:=s.ToHashSet&<integer>();e.Add(7);Writeln(c,' ',d,' ',e);Writeln(s.ToSet&<integer>(),' ',PABCSystem.ToSet&<integer>(Arr(2,2,3)));end.","{1,5,3,4} {1,6,3,4} {1,7,3,4}\n{1,3,4} {2,3}\n");
    result("begin Writeln('aba'.ToSet&<char>(),' ',ToHashSet&<char>('aba'));Writeln(ToSet&<integer>(EmptySet),' ',EmptySet.ToSet&<integer>,' ',EmptySet.ToHashSet&<integer>);var empty:EmptyCollection;Writeln(ToSet&<integer>(empty),' ',empty.ToHashSet&<integer>);end.","{a,b} {a,b}\n{} {} {}\n{} {}\n");
    result("type R=record x:integer;a:array of integer;end;begin var r:R;r.x:=1;r.a:=Arr(2);var h:=HSet(r);var c:=Copy(h);r.x:=9;var out1:=c.First;out1.x:=8;out1.a[0]:=7;Writeln(h.First.x,' ',c.First.x,' ',r.a[0]);end.","1 1 7\n");
    result("begin var s:=[1];var h:=HSet&<NewSet<integer>>(s);var c:=Copy(h);c.First.Add(2);Writeln(s,' ',h.First,' ',c.First);end.","{1,2} {1,2} {1,2}\n");
    result("var trace:string;function F(n:integer):integer;begin trace+=n;Result:=n;end;begin Writeln(HSet(F(2),F(1),F(2)),' ',trace);trace:='';Writeln(HSetInt(F(3),F(1)),' ',trace);end.","{2,1} 212\n{3,1} 31\n");
    result("function HSet(x:integer):integer:=x+10;function Copy(x:integer):integer:=x+20;begin Writeln(HSet(1),' ',PABCSystem.HSet(1,2),' ',Copy(1),' ',PABCSystem.Copy(PABCSystem.HSet(3)));end.","11 {1,2} 21 {3}\n");
    for(const auto type:{"byte","shortint","smallint","word","integer","longword","int64","uint64","real","BigInteger"})result("begin var s:=HSet&<"+std::string(type)+">(1,2,1);var c:=Copy&<"+type+">(s);c.Add(3);Writeln(s.Count,' ',c.Count);end.","2 3\n");
    for(const auto source:{"begin var h:=HSet;end.","begin var h:=HSet();end.","begin var h:=HSet(nil);end.","begin var h:=HSetInt(Seq(1,2));end.","begin var h:=HSetStr(Arr(1,2));end.","begin var h:=HSet&<integer>(Arr(1.5));end.","begin var h:=HSet&<integer,string>();end.","begin var h:=HashSet&<integer>();end.","begin var h:=HashSet&<integer>(Seq(1,2));end.","begin var h:=ToHashSet&<integer>(Arr(1.5));end.","begin var h:=Copy&<real>(HSet(1));end.","begin var h:=HSet(1);var c:=Copy(h,h);end."})compile_error(source,"E_TYPE");
    for(const auto source:{"begin var h:=HSet&<integer>(nil);end.","begin var h:=HSetInt(nil);end.","begin var h:=HSetStr(nil);end.","begin var a:array of integer;var h:=HSet(a);end.","begin var a:sequence of integer;var h:=HSet(a);end.","begin var h:=ToSet&<integer>(nil);end.","begin var h:=ToHashSet&<integer>(nil);end.","begin var e:EmptyCollection;Writeln(e.ToSet&<integer>);end."})runtime_error(source,"E_NIL");
    {
        const auto p=abc::compile("begin var h:=HSet(1,2);var c:=Copy(h);end.");
        auto bad=p;for(auto& op:bad.code)if(op.op==abc::Op::hash_set_call && (op.operand&255U)==static_cast<std::size_t>(abc::HashSetMethod::copy_value))op.operand|=static_cast<std::size_t>(abc::Type::real)<<8U;
        error([&]{abc::verify(bad);},"E_BYTECODE");
        const auto owner=static_cast<abc::Type>(64+std::distance(p.types.begin(),std::find_if(p.types.begin(),p.types.end(),[](const auto& t){return t.kind==abc::CompoundKind::hash_set;})));
        abc::Values values{p,100};const auto h=std::get<std::shared_ptr<abc::Aggregate>>(values.zero(owner,true));const std::array<abc::Value,2> add{h,std::int32_t{1}};
        (void)abc::hash_set_invoke(values,owner,abc::Type::invalid,abc::HashSetMethod::add,add,{});
        const std::array<abc::Value,1> self{h};abc::ExecutionOptions cancelled;cancelled.cancelled=[] {return true;};
        error([&]{(void)abc::hash_set_invoke(values,owner,abc::Type::invalid,abc::HashSetMethod::copy_value,self,cancelled);},"E_CANCELLED");require(h->count==1,"Canceled HashSet copy retains original");
        values.remaining=0;error([&]{(void)abc::hash_set_invoke(values,owner,abc::Type::invalid,abc::HashSetMethod::copy_value,self,{});},"E_LIMIT");require(h->count==1,"Failed HashSet copy retains original");
    }
}

void ordinal_ranges_library() {
    result("begin var r:IntRange:=1..5;Writeln(r.Low,' ',r.High,' ',r.Count,' ',r.IsEmpty,' ',r);Writeln(r.Contains(2),' ',r.Contains(2.5),' ',2.5 in r,' ',6 not in r);Writeln(r.ToArray,' ',Arr(r),' ',Lst(r),' ',HSet(r));Writeln(r.Step(2).ToArray,' ',r.Reverse.ToArray);end.","1 5 5 False 1..5\nTrue True True True\n[1,2,3,4,5] [1,2,3,4,5] [1,2,3,4,5] {1,2,3,4,5}\n[1,3,5] [5,4,3,2,1]\n");
    result("begin var r:=new CharRange('a','d');Writeln(r.Low,' ',r.High,' ',r.Count,' ',r.ToString);Writeln('b' in r,' ',r.Contains('x'),' ',r.ToArray);Writeln(Arr(r),' ',Lst(r),' ',HSet(r),' ',r.Reverse.ToArray);var z:=new CharRange;Writeln(Ord(z.Low),' ',Ord(z.High),' ',z.Count);end.","a d 4 'a'..'d'\nTrue False [a,b,c,d]\n[a,b,c,d] [a,b,c,d] {a,b,c,d} [d,c,b,a]\n0 0 1\n");
    result("begin var r:=new IntRange;Writeln(r,' ',r.Count);r:=3..1;Writeln(r.IsEmpty,' ',r.Count,' ',r.ToArray,' ',r.Reverse.ToArray);var chars:CharRange:='z'..'a';Writeln(chars.IsEmpty,' ',chars.Count,' ',chars.ToArray);end.","0..0 1\nTrue 0 [] []\nTrue 0 []\n");
    result("begin var a:=1..3;var b:=a;a:=9..10;Writeln(a,' ',b,' ',b=1..3,' ',a<>b,' ',b.Equals(new IntRange(1,3)));var seq:sequence of integer:=b;b:=7..8;Writeln(seq.ToArray,' ',b);var n:=0;foreach var x in 1..4 do n+=x;Writeln(n);end.","9..10 1..3 True True True\n[1,2,3] 7..8\n10\n");
    result("begin var r:=1+2..2*4;Writeln(r,' ',2 in 1..3,' ',1+2 in 2..4,' ',not (8 in 1..3));Writeln([1..3,9],' ',[('a')..('c')]);end.","3..8 True True True\n{9,1,2,3} {a,b,c}\n");
    result("var trace:string;function X:integer;begin trace+='x';Result:=2;end;function R:IntRange;begin trace+='r';Result:=1..3;end;begin Writeln(X in R,' ',trace);end.","True xr\n");
    result("begin var r:=1..8;var a:=Arr(9,9,9);r.CopyTo(a,1);Writeln(a);r.CopyTo(a,4);Writeln(a);var e:=3..1;e.CopyTo(a,-1);Writeln(a);end.","[9,1,2]\n[9,1,2]\n[9,1,2]\n");
    result("begin var r:=new CharRange('b','f');var a:=Arr('x','x','x');r.CopyTo(a,0);Writeln(a);end.","[b,c,d]\n");
    result("begin var r:=new IntRange((not MaxInt),MaxInt);Writeln(r.Count,' ',r.IsEmpty,' ',r.ToArray,' ',r.AsEnumerable.Count,' ',Lst(r),' ',HSet(r));end.","0 False [] 0 [] {}\n");
    result("begin var r:=new IntRange(0,MaxInt);Writeln(r.Count,' ',r.ToArray,' ',r.ToList,' ',r.AsEnumerable.Count);end.","0 [] [] 0\n");
    result("begin var r:=new IntRange(MaxInt,(not MaxInt));Writeln(r.IsEmpty,' ',r.Count,' ',r.ToArray,' ',r.ToList,' ',HSet(r));var n:=0;foreach var x in r do Inc(n);Writeln(n);var l:=Lst(9);l.AddRange(r);l.InsertRange(0,r);Writeln(l);end.","True 2 [2147483647,-2147483648] [2147483647,-2147483648] {}\n0\n[2147483647,-2147483648,9,2147483647,-2147483648]\n");
    result("begin var r:=new IntRange(9,12);Writeln(r.GetHashCode);Writeln((new CharRange('A','B')).GetHashCode);var h:=HSet(r,r,new IntRange(9,13));Writeln(h.Count,' ',h.Contains(new IntRange(9,12)));Writeln(Lst(r,r).Contains(new IntRange(9,12)));end.","1719420075\n-742607187\n2 True\nTrue\n");
    result("begin var r:=-1..-1;Writeln(r.Contains(longword(4294967295)),' ',longword(4294967295) in r,' ',uint64(4294967295) in r);end.","True True True\n");
    result("begin var r:=new IntRange(1,3);Writeln(r.Select(x->x*2).ToArray,' ',r.Where(x->x>1).Sum,' ',r.First,' ',r.Last);var l:=new List<integer>(r);Writeln(l,' ',l.Capacity);var h:=new HashSet<integer>(r);Writeln(h);Writeln(r.ToSet&<integer>);end.","[2,4,6] 5 1 3\n[1,2,3] 3\n{1,2,3}\n{1,2,3}\n");
    result("begin var r:=1..3;var n:=0;var s:=r.Step(0);Writeln(s.Take(0).Count);foreach var x in r do begin Inc(n);r:=9..10;end;Writeln(n,' ',r);end.","0\n3 9..10\n");
    result("begin var h:=HSet(1,2,3,4,5);var l:=new List<integer>;l.AddRange(h);Writeln(l,' ',l.Capacity);l.InsertRange(0,HSet(8,9));Writeln(l);var s:=SetOf(1,2,3,4,5);var other:=new List<integer>;other.AddRange(s);Writeln(other,' ',other.Capacity);end.","[1,2,3,4,5] 5\n[8,9,1,2,3,4,5]\n[1,2,3,4,5] 8\n");
    for(const auto source:{"begin var r:=new IntRange(0,MaxInt);foreach var x in r do break;end.","begin var h:=HSet(new IntRange(0,MaxInt));end."})runtime_error(source,"E_RANGE");
    for(const auto source:{"begin var r:=1..3;r.CopyTo(Arr(0),-1);end.","begin var r:=new IntRange(5,1);r.CopyTo(new integer[0],(not MaxInt));end."})runtime_error(source,"E_BOUNDS");
    runtime_error("begin var r:=3..1;r.CopyTo(nil,0);end.","E_NIL");
    runtime_error("begin var r:=1..3;r.Step(0).Count;end.","E_RANGE");
    for(const auto source:{"begin var r:=new IntRange(1);end.","begin var r:=new CharRange(1,2);end.","begin var r:=1..3;r.Low:=9;end.","begin var r:=1..3;Writeln(r.Count());end.","begin var r:CharRange:=1..3;end.","begin var r:='a'..'z';Writeln(r.Contains(1.5));end."})compile_error(source,"E_TYPE");
    compile_error("begin var r:=1..3;Writeln(r._l);end.","E_UNSUPPORTED");
    {
        auto p=abc::compile("begin var r:=1..3;Writeln(r.Count);end.");
        for(unsigned mode=0;mode<3;++mode){auto bad=p;for(auto& op:bad.code)if(op.op==abc::Op::ordinal_range_call){if(mode==0)op.operand=255;if(mode==1)op.type=abc::Type::integer;if(mode==2)op.operand|=std::size_t{1}<<32U;}error([&]{abc::verify(bad);},"E_BYTECODE");}
        for(unsigned mode=0;mode<3;++mode){auto bad=p;for(auto& t:bad.types)if(abc::ordinal_range_type(t)){if(mode==0)t.fields[0].name="low";if(mode==1)t.element=abc::Type::real;if(mode==2)t.key=abc::Type::integer;}error([&]{abc::verify(bad);},"E_BYTECODE");}
        abc::ExecutionOptions options;options.allocation_limit=10;error([&]{(void)run("begin var r:=1..100;Writeln(r.ToArray);end.","",options);},"E_LIMIT");
    }
}

void real_intervals_and_range_random() {
    result("begin var r:RealRange:=1.5..3.5;Writeln(r.Low,' ',r.High,' ',r.Size,' ',r.IsEmpty,' ',r);Writeln(2 in r,' ',3.6 not in r,' ',r.Equals(new RealRange(1.5,3.5)),' ',r=1.5..3.5);var c:=r;r:=9.0..10.0;Writeln(c,' ',r,' ',c<>r);Writeln(c.GetHashCode);end.","1.5 3.5 2 False 1.5..3.5\nTrue True True True\n1.5..3.5 9..10 True\n646184960\n");
    result("type R=RealRange;begin var z:=new R;var e:=new RealRange(5,1);Writeln(z,' ',z.Size,' ',z.IsEmpty,' ',e,' ',e.Size,' ',e.IsEmpty);Writeln((new RealRange(-0.0,0.0)).GetHashCode,' ',(new RealRange(-0.0,0.0))=z);var h:=HSet(z,z,e);Writeln(h.Count,' ',h.Contains(new RealRange(0,0)));Writeln(Lst(z,z).Contains(new RealRange(0,0)));end.","0..0 0 False 5..1 0 True\n0 True\n2 True\nTrue\n");
    result("begin Writeln(InternalRange(1,3),' ',InternalRange('a','c'),' ',PABCSystem.InternalRange(1.5,3));var r:=int64(2147483648)..int64(2147483650);Writeln(r.Size,' ',2147483649.0 in r);Writeln((new RealRange(MaxReal,-MaxReal)).Size);end.","1..3 'a'..'c' 1.5..3\n2 True\n0\n");
    result("var trace:string;function X:real;begin trace+='X';Result:=2.5;end;function R:RealRange;begin trace+='R';Result:=1.5..3.5;end;begin Writeln(X in R,' ',trace);end.","True XR\n");
    result("begin Randomize(1);var p:=Random2;var q:=Random3();var next:=Random;Randomize(1);Writeln(p=(Random,Random),' ',q=(Random,Random,Random),' ',next=Random);end.","True True True\n");
    result("begin Randomize(1);var p:=Random2(10);var q:=Random3(1,9);var next:=Random(100);Randomize(1);Writeln(p=(Random(10),Random(10)),' ',q=(Random(1,9),Random(1,9),Random(1,9)),' ',next=Random(100));end.","True True True\n");
    result("begin Randomize(2);var p:=Random2(10.0);var q:=Random3(1.5,9.5);Randomize(2);Writeln(p=(Random(10.0),Random(10.0)),' ',q=(Random(1.5,9.5),Random(1.5,9.5),Random(1.5,9.5)));Randomize(3);var c:=Random3('a','z');Randomize(3);Writeln(c=(Random('a','z'),Random('a','z'),Random('a','z')));end.","True True\nTrue\n");
    result("var calls:string;function B(x:integer):integer;begin calls+=x;Result:=x;end;begin Randomize(1);var p:=Random3(B(1),B(9));Randomize(1);Writeln(calls,' ',p=(Random(1,9),Random(1,9),Random(1,9)));end.","19 True\n");
    result("var calls:string;function R:IntRange;begin calls+='R';Result:=1..9;end;begin Randomize(1);var p:=Random2(R);var q:=Random(R);Randomize(1);Writeln(calls,' ',p=(Random(1,9),Random(1,9)),' ',q=Random(1,9));end.","RR True True\n");
    result("begin Randomize(1);var a:=Random(new CharRange('a','z'));var b:=Random2('a'..'z');var c:=PABCSystem.Random3(new RealRange(1,9));Randomize(1);Writeln(a=Random('a','z'),' ',b=(Random('a','z'),Random('a','z')),' ',c=(Random(1.0,9.0),Random(1.0,9.0),Random(1.0,9.0)));end.","True True True\n");
    result("function A(n:integer):integer;begin if n=0 then Result:=1 else begin var p:=Random2(A(n-1),9);Result:=p.Item1;end;end;function B(n:integer):integer;begin if n=0 then Result:=1 else begin var lo:=B(n-1);Result:=Random(lo,9);Random(lo,9);end;end;begin Randomize(1);var x:=A(5);var next:=Random;Randomize(1);Writeln(x=B(5),' ',next=Random);end.","True True\n");
    result("begin var r:=1..9;Randomize(1);var a:=ArrRandomInteger(6,r);var m:=MatrRandomInteger(2,3,r);Randomize(1);var b:=ArrRandomInteger(6,1,9);var n:=MatrRandomInteger(2,3,1,9);Writeln(a.SequenceEqual(b),' ',m.Row(0).SequenceEqual(n.Row(0)),' ',m.Row(1).SequenceEqual(n.Row(1)));end.","True True True\n");
    result("begin var r:=1.5..9.5;Randomize(1);var a:=ArrRandomReal(6,r,4);Randomize(1);Writeln(a.SequenceEqual(ArrRandomReal(6,1.5,9.5,4)));Randomize(1);var m:=MatrRandomReal(2,3,r,99);Randomize(1);var n:=MatrRandomReal(2,3,1.5,9.5,2);Writeln(m.Row(0).SequenceEqual(n.Row(0)),' ',m.Row(1).SequenceEqual(n.Row(1)));end.","True\nTrue True\n");
    result("var calls:string;function M:integer;begin calls+='M';Result:=1;end;function N:integer;begin calls+='N';Result:=3;end;function R:RealRange;begin calls+='R';Result:=1.5..9.5;end;function D:integer;begin calls+='D';Result:=-1;end;begin Randomize(1);var m:=MatrRandomReal(M,N,R,D);Randomize(1);var n:=MatrRandomReal(1,3,1.5,9.5,2);Writeln(calls,' ',m.Row(0).SequenceEqual(n.Row(0)));end.","MNRD True\n");
    result("begin Randomize(1);var m:=MatrRandomReal(1,3,new RealRange(1.5,9.5));Randomize(1);Writeln(m.Row(0).SequenceEqual(MatrRandomReal(1,3,1.5,9.5,2).Row(0)));var a:=ArrRandomReal(0,1.5..9.5,-1);Writeln(a.Length);end.","True\n0\n");
    result("function Random2(x:integer):integer:=x+10;begin Writeln(Random2(1));Randomize(1);var p:=PABCSystem.Random2(1..9);Randomize(1);Writeln(p=(Random(1,9),Random(1,9)));end.","11\nTrue\n");
    runtime_error("begin Writeln((new RealRange(-MaxReal,MaxReal)).Size);end.","E_OVERFLOW");
    result("begin Randomize(1);var a:=ArrRandomReal(4,1.5..9.5,-1);Randomize(1);Writeln(a.SequenceEqual(ArrRandomReal(4,1.5,9.5,-1)));end.","True\n");
    runtime_error("begin ArrRandomReal(1,1.5..9.5,16);end.","E_RANGE");
    runtime_error("begin var p:=Random2(-1);end.","E_RANGE");
    for(const auto source:{"begin var r:=new RealRange(1);end.","begin var r:=new RealRange(False,2);end.","begin var r:=1.5..3.5;r.Low:=1;end.","begin var r:=1.5..3.5;Writeln(r.Size());end.","begin var r:=1.5..3.5;Writeln(r.Equals(1..3));end.","begin Random2('abc');end.","begin ArrRandomInteger(3,'a'..'z');end.","begin ArrRandomReal(3,1..9,2);end.","begin InternalRange(1);end."})compile_error(source,"E_TYPE");
    compile_error("begin var r:=1.5..3.5;foreach var x in r do Writeln(x);end.","E_UNSUPPORTED");
    compile_error("begin var r:=1.5..3.5;Writeln(r.Count);end.","E_UNSUPPORTED");
    {
        auto p=abc::compile("begin var r:=1.5..3.5;Writeln(r.Size);end.");
        for(unsigned mode=0;mode<3;++mode){auto bad=p;for(auto& op:bad.code)if(op.op==abc::Op::real_interval_call){if(mode==0)op.operand=255;if(mode==1)op.type=abc::Type::integer;if(mode==2)op.operand|=std::size_t{1}<<32U;}error([&]{abc::verify(bad);},"E_BYTECODE");}
        for(unsigned mode=0;mode<3;++mode){auto bad=p;for(auto& t:bad.types)if(abc::real_interval_type(t)){if(mode==0)t.fields[0].name="low";if(mode==1)t.element=abc::Type::integer;if(mode==2)t.key=abc::Type::integer;}error([&]{abc::verify(bad);},"E_BYTECODE");}
    }
}

void random_sequences_library() {
    {std::string query="0";for(unsigned i=0;i<100;++i)query="s.Take("+query+").Count";result("begin var s:=SeqRandom(1,1,9);Writeln("+query+");end.","0\n");}
    {std::string query="0";for(unsigned i=0;i<100;++i)query="s.ElementAt("+query+")";result("begin var s:=Seq(0);Writeln("+query+");end.","0\n");}
    {std::string target="x";for(unsigned i=0;i<100;++i)target+=".next";result("type C=class public next:C;end;var x:C;begin if False then "+target+":=x;end.","");}
    result("begin var a:=Arr(1,2,3);Writeln(a.ToSet&<integer>().Count);end.","3\n");
    compile_error("begin var a:=Arr(1,2,3);Writeln(a.ToSet&<real>().Count);end.","E_TYPE");
    result("begin Randomize(1);var s:=SeqRandom(3,1,9);var before:=Random(100);var a:=s.ToArray;Randomize(1);Writeln(before=Random(100),' ',a.SequenceEqual(Arr(Random(1,9),Random(1,9),Random(1,9))));end.","True True\n");
    result("begin Randomize(1);var s:=SeqRandomInteger(3,1,9);var a:=s.ToArray;var b:=s.ToArray;Randomize(1);Writeln(a.SequenceEqual(Arr(Random(1,9),Random(1,9),Random(1,9))),' ',b.SequenceEqual(Arr(Random(1,9),Random(1,9),Random(1,9))));end.","True True\n");
    result("begin Randomize(1);var s:=SeqRandomReal(3,1.5,9.5);var a:=s.ToArray;Randomize(1);Writeln(a.SequenceEqual(Arr(RandomReal(1.5,9.5,1),RandomReal(1.5,9.5,1),RandomReal(1.5,9.5,1))));Randomize(1);var b:=SeqRandomReal(3,1.5,9.5,-1).ToArray;Randomize(1);Writeln(b.SequenceEqual(Arr(Random(1.5,9.5),Random(1.5,9.5),Random(1.5,9.5))));end.","True\nTrue\n");
    result("begin Randomize(1);var s:=SeqRandom(5,1,9);Writeln(s.Count);var next:=Random(100);Randomize(1);for var i:=1 to 5 do Random(1,9);Writeln(next=Random(100));end.","5\nTrue\n");
    result("begin Randomize(1);var s:=SeqRandom(5,1,9);Writeln(s.Take(0).Count,' ',s.Take(2).Count);var next:=Random(100);Randomize(1);Random(1,9);Random(1,9);Writeln(next=Random(100));end.","0 2\nTrue\n");
    result("begin Randomize(1);var s:=SeqRandom(3,1,9);var first:=s.First;var next:=Random(100);Randomize(1);Writeln(first=Random(1,9),' ',next=Random(100));var large:=SeqRandom(MaxInt,1,9);Randomize(1);var x:=large.First;Randomize(1);Writeln(x=Random(1,9));end.","True True\nTrue\n");
    result("begin Randomize(1);var s:=SeqRandomInteger(3,1,9);Randomize(2);var a:=s.ToArray;Randomize(2);Writeln(a.SequenceEqual(Arr(Random(1,9),Random(1,9),Random(1,9))));end.","True\n");
    result("var trace:string;function N:integer;begin trace+='N';Result:=2;end;function A:integer;begin trace+='A';Result:=1;end;function B:integer;begin trace+='B';Result:=9;end;begin var s:=SeqRandom(N,A,B);Writeln(trace);Writeln(s.Count,' ',trace);end.","NAB\n2 NAB\n");
    result("function Make(n,a,b:integer):sequence of integer:=SeqRandom(n,a,b);begin Randomize(1);var s:=Make(2,1,9);var t:=Make(2,10,19);var a:=s.ToArray;var b:=t.ToArray;Randomize(1);Writeln(a.SequenceEqual(Arr(Random(1,9),Random(1,9))),' ',b.SequenceEqual(Arr(Random(10,19),Random(10,19))));end.","True True\n");
    result("begin var lo:=1;var hi:=9;var s:=SeqRandomInteger(2,lo,hi);lo:=10;hi:=19;Randomize(1);var a:=s.ToArray;Randomize(1);Writeln(a.SequenceEqual(Arr(Random(1,9),Random(1,9))));end.","True\n");
    result("begin Randomize(1);var a:=SeqRandomReal(2,3).ToArray;Randomize(1);Writeln(a.SequenceEqual(Arr(RandomReal(3,10,1),RandomReal(3,10,1))));Writeln(SeqRandom.Count,' ',SeqRandomInteger.Count,' ',PABCSystem.SeqRandomReal.Count);end.","True\n10 10 10\n");
    result("begin Writeln(SeqRandom(0,0,MaxInt).Count,' ',SeqRandom(-1,0,MaxInt).Count,' ',SeqRandomInteger(not MaxInt,0,MaxInt).Count,' ',SeqRandomReal(0,0,1,99).Count);var s:=SeqRandomReal(2,0,1,99);Writeln(s.Take(0).Count);end.","0 0 0 0\n0\n");
    result("begin var l:=SeqRandom(5,1,9).ToList;Writeln(l.Count,' ',l.Capacity);var a:=SeqRandom(0).ToArray;Writeln(a.Length);end.","5 8\n0\n");
    result("begin Randomize(1);var s:=SeqRandom(2,1,9);var a:=s.Select(x->begin Randomize(1);Result:=x;end).ToArray;Randomize(1);var x:=Random(1,9);Writeln(a.SequenceEqual(Arr(x,x)));end.","True\n");
    result("function SeqRandom(n:integer):integer:=n+10;begin Writeln(SeqRandom(1),' ',PABCSystem.SeqRandom(2,1,9).Count);end.","11 2\n");
    runtime_error("begin var s:=SeqRandom(1,0,MaxInt);Writeln(s.Take(0).Count);s.First;end.","E_OVERFLOW");
    runtime_error("begin var s:=SeqRandomReal(1,0,1,16);s.First;end.","E_RANGE");
    runtime_error("begin var s:=SeqRandom(1,1 div 0,9);end.","E_DIV_ZERO");
    for(const auto source:{"begin var s:=SeqRandom('bad');end.","begin var s:=SeqRandomReal(1.5);end.","begin var s:=SeqRandom(1,1,9,2);end.","begin var s:=SeqRandomReal(1,0,1,'bad');end.","begin var s:=SeqRandom(1,1..9);end."})compile_error(source,"E_TYPE");
    {
        auto p=abc::compile("begin var s:=SeqRandom(3,1,9);end.");const auto owner=static_cast<abc::Type>(64+std::distance(p.types.begin(),std::find_if(p.types.begin(),p.types.end(),[](const auto& t){return t.kind==abc::CompoundKind::sequence && t.element==abc::Type::integer;})));
        for(unsigned mode=0;mode<3;++mode){auto bad=p;for(auto& op:bad.code)if(op.op==abc::Op::random_sequence){if(mode==0)op.operand=255;if(mode==1)op.type=abc::Type::integer;if(mode==2)op.operand|=std::size_t{1}<<32U;}error([&]{abc::verify(bad);},"E_BYTECODE");}
        abc::Values values{p,200};int draws=0;values.invoke_builtin=[&](std::size_t,std::span<const abc::Value> arguments)->abc::Value{require(arguments.size()==2 && std::get<std::int32_t>(arguments[0])==1 && std::get<std::int32_t>(arguments[1])==9,"Random cursor retains typed captured bounds");return std::int32_t{++draws};};
        const std::array<abc::Value,3> args{std::int32_t{3},std::int32_t{1},std::int32_t{9}};
        const auto s=abc::random_sequence_create(values,owner,abc::RandomSequenceMethod::integer,args);auto a=abc::sequence_begin(values,s),b=abc::sequence_begin(values,s);require(draws==0 && !abc::sequence_known_length(a,{}),"Random construction/opening stays lazy and does not expose a count shortcut");
        require(abc::sequence_resume(values,a,0,{}) && std::get<std::int32_t>(abc::sequence_at(values,a,0,{}))==1 && abc::sequence_resume(values,a,0,{}) && draws==1,"Repeated Current and resume do not consume another random sample");
        require(abc::sequence_resume(values,b,0,{}) && std::get<std::int32_t>(abc::sequence_at(values,b,0,{}))==2,"Independent cursors share the execution random stream");
        require(abc::sequence_resume(values,a,1,{}) && std::get<std::int32_t>(abc::sequence_at(values,a,1,{}))==3 && std::get<std::int32_t>(abc::sequence_at(values,b,0,{}))==2,"Interleaved cursor positions keep independent Current values");
        require(abc::sequence_resume(values,a,2,{}) && !abc::sequence_resume(values,a,3,{}) && draws==4,"Random exhaustion consumes no extra sample");
        abc::sequence_dispose(a);require(!abc::sequence_resume(values,a,4,{}) && draws==4,"Disposed random cursor does not draw");
        auto c=abc::sequence_begin(values,s);abc::ExecutionOptions cancelled;cancelled.cancelled=[] {return true;};error([&]{(void)abc::sequence_resume(values,c,0,cancelled);},"E_CANCELLED");require(draws==4,"Canceled random resume does not draw");
        abc::ExecutionOptions limited;limited.instruction_limit=1;error([&]{(void)abc::sequence_resume(values,c,2,limited);},"E_LIMIT");require(draws==5 && std::get<std::int32_t>(abc::sequence_at(values,c,0,{}))==5,"Limited random advancement retains completed samples and cached Current");
        values.remaining=3;error([&]{(void)abc::random_sequence_create(values,owner,abc::RandomSequenceMethod::integer,args);},"E_LIMIT");
    }
}

void membership_library() {
    result("begin var a:=Arr(1,2,3);Writeln(2 in a,' ',4 in a,' ',4 not in a,' ',not (2 not in a));Writeln(1+1 in a = True,' ',(2 in a) and (4 not in a));var l:=Lst(4,5);Writeln(4 in l,' ',2 not in l);end.","True False True True\nTrue True\nTrue True\n");
    result("begin Writeln('bc' in 'abcd',' ','BC' not in 'abcd',' ','' in 'abcd');Writeln('abcd'.Contains('bc'),' ','abcd'.Contains('BC'),' ',''.Contains(''));Writeln('b' in 'abc',' ','abc'.Contains('b'));Writeln('é' in 'é',' ',#55357 in '😀',' ',#0 in 'a'#0'b');end.","True True True\nTrue False True\nTrue True\nFalse True True\n");
    result("begin var a:=new string[2];a[0]:=nil;a[1]:='';Writeln(nil in a,' ','' in a,' ','abc' not in a);var l:=LstStr(nil,'abc');Writeln(nil in l,' ','' not in l);end.","True True True\nTrue True\n");
    for(const auto type:{"byte","shortint","smallint","word","integer","longword","int64","uint64","real","BigInteger"})result("begin var a:=new "+std::string(type)+"[2];a[1]:=7;Writeln(7 in a,' ',8 not in a);end.","True True\n");
    result("type E=(A,B,C);R=record x:integer;s:string;end;begin Writeln(B in Arr(A,B),' ',C not in Lst(A,B));var r:R;r.x:=1;var a:=Arr(r);Writeln(r in a);r.x:=2;Writeln(r not in a);var t:=Rec(1,'abc');Writeln(t in Arr(t));end.","True True\nTrue\nTrue\nTrue\n");
    result("type IntArray=array of integer;C=class public x:integer;end;begin var c:=new C;var other:=new C;var a:=Arr(c);Writeln(c in a,' ',other not in a);var x:=Arr(1);var y:=Arr(1);var nested:=new IntArray[1];nested[0]:=x;Writeln(x in nested,' ',y not in nested);end.","True True\nTrue True\n");
    result("function F(x:integer):integer:=x+1;begin var f1:integer->integer:=F;Writeln(F in Arr(f1));end.","True\n");
    result("begin var m:=new integer[2,3]((1,2,3),(4,5,6));Writeln(5 in m,' ',9 not in m);var empty:=new integer[3,0];Writeln(1 not in empty);var text:=new string[1,2];text[0,0]:=nil;Writeln(nil in text,' ','' in text);end.","True True\nTrue\nTrue True\n");
    result("begin var calls:=0;var s:=SeqGen(10,i->begin Inc(calls);Result:=i;end);Writeln(3 in s,' ',calls);calls:=0;Writeln(20 not in s,' ',calls);Writeln('b' in 'abc'.AsEnumerable);end.","True 4\nTrue 10\nTrue\n");
    result("var trace:string;n:integer:=1;function Item:integer;begin trace+='I';Result:=n;end;function Items:array of integer;begin trace+='C';n:=2;Result:=Arr(1);end;begin Writeln(Item in Items,' ',n,' ',trace);end.","True 2 IC\n");
    result("var trace:string;function Item:string;begin trace+='I';Result:='bc';end;function Text:string;begin trace+='C';Result:='abcd';end;begin Writeln(Item in Text,' ',trace);trace:='';Writeln(Text.Contains(Item),' ',trace);end.","True IC\nTrue CI\n");
    result("type R=record x:integer;end;var item:R;function Items:array of R;begin var old:=item;item.x:=9;Result:=Arr(old);end;begin item.x:=1;Writeln(item in Items,' ',item.x);end.","True 9\n");
    result("begin var a:array of integer;Writeln(False and (1 in a),' ',True or (1 in a));end.","False True\n");
    for(const auto source:{"begin Writeln(1 in 2);end.","begin Writeln(1 in 'abc');end.","begin Writeln('abc' in Arr(1,2));end.","begin Writeln(1.5 in Arr(1,2));end.","type E1=(A,B);E2=(C,D);begin Writeln(A in Arr(C,D));end.","begin Writeln('abc'.Contains(1));end.","begin Writeln('abc'.Contains());end.","begin Writeln(nil in nil);end.","uses Collections;begin var set1:=new SimpleSet<integer>;Writeln(1 in set1);end."})compile_error(source,"E_TYPE");
    compile_error("begin Writeln(2 not Arr(1,2));end.","E_SYNTAX");
    runtime_error("begin var a:array of integer;Writeln(1 in a);end.","E_ARGUMENT");
    for(const auto source:{"begin var a:array[,] of integer;Writeln(1 not in a);end.","begin var l:List<integer>;Writeln(1 in l);end.","begin var s:sequence of integer;Writeln(1 in s);end.","begin var s:string:=nil;Writeln('abc' in s);end.","begin Writeln(nil in 'abc');end.","begin Writeln('abc'.Contains(nil));end."})runtime_error(source,"E_NIL");
    {
        const auto p=abc::compile("function Item:integer;begin Write('I');Result:=1;end;function Items:array of integer;begin Write('C');Result:=nil;end;begin\nWriteln(Item in Items);end.");std::istringstream in;std::ostringstream out;
        try{abc::execute(p,in,out);require(false,"Expected membership nil failure");}catch(const abc::Error& e){require(e.code=="E_ARGUMENT" && e.location.line==2 && !e.russian.empty(),"Membership nil error is bilingual and located at the operator");}require(out.str()=="IC","Membership evaluates item then collection before nil validation");
    }
    {
        const auto p=abc::compile("function Item:string;begin Write('I');Result:=nil;end;function Text:string;begin Write('C');Result:=nil;end;begin\nWriteln(Text.Contains(Item));end.");std::istringstream in;std::ostringstream out;
        try{abc::execute(p,in,out);require(false,"Expected string nil receiver failure");}catch(const abc::Error& e){require(e.code=="E_NIL" && std::string_view(e.what())=="Cannot access a nil reference" && !e.russian.empty(),"String receiver nil takes precedence over nil substring");}require(out.str()=="CI","Contains evaluates receiver and substring once before validation");
    }
    {
        auto p=abc::compile("begin var m:=new integer[1,1];Writeln(1 in m,' ','bc' in 'abc',' ',1 in Arr(1));end.");
        for(unsigned mode=0;mode<4;++mode){auto bad=p;for(auto& op:bad.code)if(op.op==abc::Op::compound_call){if(mode==0)op.operand=999;if(mode==1)op.type=abc::Type::integer;if(mode==2 && op.operand==static_cast<std::size_t>(abc::CompoundMethod::matrix_in))op.operand=static_cast<std::size_t>(abc::CompoundMethod::sequence_in);if(mode==3 && op.operand==static_cast<std::size_t>(abc::CompoundMethod::sequence_in))op.operand=static_cast<std::size_t>(abc::CompoundMethod::matrix_in);}error([&]{abc::verify(bad);},"E_BYTECODE");}
    }
    {
        abc::Program p;abc::Values values{p,100};const std::array<abc::Value,2> args{std::u16string(1000,u'a')+u'b',std::u16string(2000,u'a')};abc::ExecutionOptions options;options.instruction_limit=100;
        error([&]{(void)abc::compound_invoke(values,abc::Type::string,abc::CompoundMethod::string_in,args,options);},"E_LIMIT");options.instruction_limit=10000;options.cancelled=[] {return true;};error([&]{(void)abc::compound_invoke(values,abc::Type::string,abc::CompoundMethod::string_in,args,options);},"E_CANCELLED");
    }
}

void array_operator_library() {
    result("begin var a:=Arr(1,2);var b:=Arr(3,4);var c:=a+b;c[0]:=9;Writeln(a,' ',b,' ',c,' ',c=a);Writeln(a*3,' ',2*a,' ',a*0);end.","[1,2] [3,4] [9,2,3,4] False\n[1,2,1,2,1,2] [1,2,1,2] []\n");
    result("begin var a:=new integer[0];var b:=a+a;var c:=a*0;Writeln(b=nil,' ',c=nil,' ',a=b,' ',b=c,' ',b.Length);end.","False False False False 0\n");
    for(const auto type:{"byte","shortint","smallint","word","integer","longword","int64","uint64","real","BigInteger"}) {
        result("begin var a:=new "+std::string(type)+"[1];a[0]:=2;var b:=a+a;var c:=3*a;Writeln(b,' ',c);end.","[2,2] [2,2,2]\n");
        const auto p=abc::compile("begin var a:=new "+std::string(type)+"[1];var b:=a+a;var c:=a*2;end.");
        require(p.locals[p.locals.size()-1].type==p.locals[p.locals.size()-2].type,"Array repetition and concatenation retain their exact array type");
    }
    result("type E=(A,B);begin Writeln(Arr(A,B)*2,' ',Arr(True)+Arr(False),' ',Arr('a','b')*2);var a:=new string[2];a[0]:=nil;a[1]:='';var b:=a+a;Writeln(b[0]=nil,' ',b[1]=nil,' ',b[2]=nil,' ',b[3].Length);end.","[A,B,A,B] [True,False] [a,b,a,b]\nTrue False True 0\n");
    result("type Inner=record x:integer;end;R=record n:Inner;a:array of integer;end;begin var r:R;r.n.x:=1;r.a:=Arr(2);var a:=Arr(r);var b:=a*2;var c:=a+a;b[0].n.x:=9;c[1].n.x:=8;b[0].a[0]:=7;Writeln(a[0].n.x,' ',b[1].n.x,' ',c[0].n.x,' ',a[0].a[0],' ',c[1].a[0]);end.","1 1 1 7 7\n");
    result("type C=class public x:integer;end;begin var c:=new C;c.x:=1;var a:=Arr(c);var b:=a*2;var d:=a+a;b[0].x:=8;Writeln(c.x,' ',b[1]=c,' ',d[1]=c);b[0]:=nil;Writeln(a[0]=c,' ',b[1]=c);end.","8 True True\nTrue True\n");
    result("begin var a:=Arr(Rec(1,'abc'));var b:=a+a;var c:=2*a;Writeln(b,' ',c);var f:integer->integer:=x->x+1;var callbacks:=Arr(f)*2;Writeln(callbacks[1](4));end.","[(1,abc),(1,abc)] [(1,abc),(1,abc)]\n5\n");
    result("begin var a:=Arr(Encoding.UTF8);var b:=a+a;var c:=a*2;Writeln(b[1]=c[0],' ',c[1].CodePage);end.","True 65001\n");
    result("var a:array of integer;trace:string;function Left:array of integer;begin trace+='L';Result:=a;end;function Right:array of integer;begin trace+='R';a[0]:=7;a:=Arr(9);Result:=Arr(2);end;begin a:=Arr(1);var c:=Left+Right;Writeln(c,' ',a,' ',trace);end.","[7,2] [9] LR\n");
    result("var a:array of integer;trace:string;function Items:array of integer;begin trace+='A';Result:=a;end;function Count:integer;begin trace+='C';a[0]:=7;Result:=2;end;begin a:=Arr(1);Writeln(Items*Count,' ',trace);trace:='';Writeln(Count*Items,' ',trace);end.","[7,7] AC\n[7,7] CA\n");
    result("type C=class public a:array of integer;property Items:array of integer read a write a;end;begin var c:=new C;c.a:=Arr(1);var old:=c.a;c.Items+=Arr(2);c.Items*=2;Writeln(old,' ',c.a);var l:=new List<array of integer>;l.Add(Arr(3));l[0]+=Arr(4);Writeln(l[0]);end.","[1] [1,2,1,2]\n[3,4]\n");
    result("procedure Extend(var a:array of integer);begin a:=a+Arr(3);end;function F(a:array of integer):array of integer:=a*2;begin var a:=Arr(1,2);Extend(a);Writeln(F(a));Writeln(SeqGen(2,i->a*2).Select(x->x.Length).ToArray);end.","[1,2,3,1,2,3]\n[6,6]\n");
    for(const auto source:{"begin var a:=Arr(1);a+=Arr(2);end.","begin var a:=Arr(1);a*=2;end.","begin Writeln(Arr(1)+Arr(1.5));end.","begin Writeln(Arr(1)+Lst(2));end.","begin Writeln(Arr(1)*1.5);end.","begin Writeln(True*Arr(1));end.","begin var m:=new integer[1,1];Writeln(m+m);end.","begin var m:=new integer[1,1];Writeln(m*2);end.","begin Writeln(nil+nil);end."})compile_error(source,"E_TYPE");
    for(const auto source:{"begin var a:array of integer;Writeln(a+Arr(1));end.","begin var a:array of integer;Writeln(Arr(1)+a);end.","begin var a:=Arr(1);Writeln(a+nil);end.","begin var a:=Arr(1);Writeln(nil+a);end.","begin var a:array of integer;Writeln(a*0);end.","begin var a:array of integer;Writeln((-1)*a);end."})runtime_error(source,"E_NIL");
    runtime_error("begin Writeln(Arr(1)*(-1));end.","E_RANGE");runtime_error("begin Writeln((-1)*Arr(1,2));end.","E_RANGE");
    runtime_error("begin Writeln(Arr(1,2)*MaxInt);end.","E_OVERFLOW");runtime_error("begin var a:=new integer[0];Writeln(a*MaxInt);end.","E_LIMIT");
    {
        const auto p=abc::compile("function Left:array of integer;begin Write('L');Result:=nil;end;function Right:array of integer;begin Write('R');Result:=Arr(1);end;begin\nWriteln(Left+Right);end.");std::istringstream in;std::ostringstream out;
        try{abc::execute(p,in,out);require(false,"Expected array concat nil failure");}catch(const abc::Error& e){require(e.code=="E_NIL" && e.location.line==2 && !e.russian.empty(),"Array nil error retains location and both languages");}require(out.str()=="LR","Both concatenation operands run before nil validation");
    }
    {
        auto p=abc::compile("begin var m:=new integer[0,0];Writeln(Arr(1)+Arr(2));end.");const auto matrix=static_cast<abc::Type>(64+std::distance(p.types.begin(),std::find_if(p.types.begin(),p.types.end(),[](const auto& t){return t.kind==abc::CompoundKind::array && t.rank==2;})));
        for(unsigned mode=0;mode<4;++mode){auto bad=p;for(auto& op:bad.code)if(op.op==abc::Op::compound_call){if(mode==0)op.operand=999;if(mode==1)op.type=matrix;if(mode==2)op.type=abc::Type::integer;if(mode==3)op.operand=static_cast<std::size_t>(abc::CompoundMethod::list_concat);}error([&]{abc::verify(bad);},"E_BYTECODE");}
    }
    {
        const auto p=abc::compile("begin var a:=Arr(1);end.");const auto owner=static_cast<abc::Type>(64+std::distance(p.types.begin(),std::find_if(p.types.begin(),p.types.end(),[](const auto& t){return t.kind==abc::CompoundKind::array && t.element==abc::Type::integer;})));
        abc::Values values{p,20};auto a=values.array(owner,2);values.write(a->items[0],std::int32_t{7});const std::array<abc::Value,2> repeat{a,std::int32_t{100}};
        error([&]{(void)abc::compound_invoke(values,owner,abc::CompoundMethod::array_repeat,repeat,{});},"E_LIMIT");require(std::get<std::int32_t>(a->items[0]->value)==7 && a->items.size()==2,"Failed repeat leaves source cells intact");
        abc::ExecutionOptions options;options.instruction_limit=1;error([&]{(void)abc::compound_invoke(values,owner,abc::CompoundMethod::array_repeat,repeat,options);},"E_LIMIT");options.instruction_limit=10000;options.cancelled=[] {return true;};const auto before=values.remaining;
        error([&]{(void)abc::compound_invoke(values,owner,abc::CompoundMethod::array_repeat,repeat,options);},"E_CANCELLED");require(values.remaining==before,"Canceled repeat does not allocate result cells");
    }
}

void compound_assignments() {
    runtime_error("begin var s:=SSetStr('x');s+=nil;end.","E_NIL");
    runtime_error("begin var s:=SSetStr('x');s-=nil;end.","E_NIL");
    result("begin var i:=5;i+=2;i-=1;i*=3;var r:=9.0;r/=2;r+=1;r-=0.5;r*=2;Writeln(i,' ',r);end.","18 10\n");
    for(const auto name:{"byte","shortint","smallint","word","integer","longword","int64","uint64"}) {
        result("begin var x:"+std::string(name)+":=2;x+=3;x*=4;x-=1;Writeln(x);end.","19\n");
        compile_error("begin var x:"+std::string(name)+":=6;x/=2;end.","E_TYPE");
    }
    result("begin var x:=1;var y:int64:=2;var z:uint64:=3;x+=y;x+=z;Writeln(x);end.","6\n");
    result("var x:integer:=1;function Right:integer;begin x:=10;Result:=2;end;begin x+=Right;Writeln(x);end.","3\n");
    result("var s:string:='old';function Right:string;begin s:='changed';Result:='!';end;begin s+=Right;Writeln(s);s*=2;Writeln(s);s*=(-3);Writeln('[',s,']');end.","changed!\nchanged!changed!\n[]\n");
    result("begin var s:string:=nil;s+=nil;Writeln(s=nil,' ',s.Length);s+='A';s+=42;s+=1.5;Writeln(s);Writeln('x'+42,' ',1.5+'x');end.","False 0\nA421.5\nx42 1.5x\n");
    result("var p:BigInteger:=1bi;function Right:BigInteger;begin p:=10bi;Result:=2bi;end;begin p+=Right;p*=3;p-=1;Writeln(p);end.","35\n");
    result("procedure Update(var x:integer);begin x+=2;end;function F:integer;begin Result+=3;Result*=2;end;begin var x:=1;Update(x);Writeln(x,' ',F);var total:=0;var action:procedure(x:integer):=x->total+=x;action(5);Writeln(total);end.","3 6\n5\n");
    result("begin var total:=0;var action:procedure(x:integer):=x->total+=x;Arr(1,2,3).ForEach(action);Writeln(total);end.","6\n");
    result("type R=record x:integer;s:string;b:BigInteger;end;begin var r:R;r.x+=4;r.s+='hello';r.b+=2;var a:=new R[1];a[0]:=r;a[0].x*=2;a[0].s+='!';a[0].b*=3;Writeln(r,' ',a[0]);end.","(4,hello,2) (8,hello!,6)\n");
    result("type C=class public x:integer:=1;s:string:='a';end;var c:=new C;trace:string;function Obj:C;begin trace+='C';Result:=c;end;function Right:integer;begin trace+='R';Result:=2;end;begin Obj.x+=Right;Writeln(c.x,' ',trace);Obj.s+='b';Writeln(c.s);end.","3 CCR\nab\n");
    result("type C=class public x:integer:=1;function GetX:integer;begin Write('G');Result:=x;end;procedure SetX(v:integer);begin Write('S');x:=v;end;property Value:integer read GetX write SetX;end;var c:=new C;function Obj:C;begin Write('C');Result:=c;end;function Right:integer;begin Write('R');Result:=2;end;begin Obj.Value+=Right;Writeln(' ',c.x);end.","CCGRS 3\n");
    result("type C=class public s:string:='old';property Value:string read s write s;end;var c:=new C;function Right:string;begin c.s:='changed';Result:='!';end;begin c.Value+=Right;Writeln(c.Value);end.","old!\n");
    result("type C=class public p:BigInteger:=9bi;property Value:BigInteger read p write p;end;begin var c:=new C;c.Value/=2bi;Writeln(c.Value);end.","4\n");
    for(const auto& [type,trace]:std::initializer_list<std::pair<std::string_view,std::string_view>>{{"integer","AIAR"},{"byte","AIAIR"},{"real","AIAR"},{"longword","AIAR"}}) {
        result("var a:array of "+std::string(type)+";trace:string;function Arr1:array of "+std::string(type)+";begin trace+='A';Result:=a;end;function Index:integer;begin trace+='I';Result:=0;end;function Right:"+std::string(type)+";begin trace+='R';Result:=2;end;begin a:=new "+std::string(type)+"[1];a[0]:=1;Arr1()[Index()]+=Right;Writeln(a[0],' ',trace);end.","3 "+std::string(trace)+"\n");
    }
    result("var m:array[,] of integer;trace:string;function Matr1:array[,] of integer;begin trace+='A';Result:=m;end;function Row:integer;begin trace+='i';Result:=0;end;function Col:integer;begin trace+='j';Result:=0;end;function Right:integer;begin trace+='R';Result:=2;end;begin m:=new integer[1,1];m[0,0]:=1;Matr1()[Row(),Col()]+=Right;Writeln(m[0,0],' ',trace);end.","3 AijAijR\n");
    result("var l:List<integer>;trace:string;function Lst1:List<integer>;begin trace+='L';Result:=l;end;function Index:integer;begin trace+='I';Result:=0;end;function Right:integer;begin trace+='R';Result:=2;end;begin l:=Lst(1);Lst1()[Index()]+=Right;Writeln(l[0],' ',trace);end.","3 LILIR\n");
    result("function F:integer;begin var a:=Arr(1);a[0]+=2;Result:=a[0];end;begin Writeln(F,' ',SeqGen(2,i->F).ToArray);end.","3 [3,3]\n");
    result("begin var l:=Lst(1);var alias1:=l;l+=2;l+=Lst(3,4);l+=l;Writeln(l,' ',l=alias1);var c:=l+Lst(5);Writeln(c,' ',c=l);Writeln(Lst(1,2)*2,' ',2*Lst(3));end.","[1,2,3,4,1,2,3,4] True\n[1,2,3,4,1,2,3,4,5] False\n[1,2,1,2] [3,3]\n");
    result("var l:List<integer>;function Right:integer;begin l:=Lst(9);Result:=2;end;begin l:=Lst(1);var original:=l;l+=Right;Writeln(original,' ',l);end.","[1,2] [9]\n");
    result("type C=class public l:List<integer>;property Value:List<integer> read l write l;end;begin var c:=new C;c.l:=Lst(1);var old:=c.l;c.Value+=Lst(2);Writeln(old,' ',c.l,' ',old=c.l);c.Value*=2;Writeln(c.l);end.","[1] [1,2] False\n[1,2,1,2]\n");
    result("type R=record x:integer;end;begin var r:R;r.x:=7;var l:=new List<R>;l+=r;r.x:=9;Writeln(l[0].x);var callbacks:=new List<integer->integer>;callbacks+=x->x+1;Writeln(callbacks[0](4));end.","7\n5\n");
    result("uses Collections;begin var s:=new Stack<integer>;var q:=new Queue<integer>;s+=1;s+=2;q+=3;q+=4;Writeln(s.Pop,' ',q.Dequeue);var n:=new SingleNode<string>('a',nil);n.Data+='b';Writeln(n.Data);var d:=new DynArray<integer>;d.Count+=2;d[0]+=3;Writeln(d[0],' ',d.Count);var map:=new AssocArray<string,integer>;map['x']:=1;map['x']+=2;Writeln(map['x']);end.","2 3\nab\n3 2\n3\n");
    result("uses Collections;var n:SingleNode<string>;function Right:string;begin n.Data:='changed';Result:='!';end;begin n:=new SingleNode<string>('old',nil);n.Data+=Right;Writeln(n.Data);end.","old!\n");
    result("var a:array of string;function Right:string;begin a:=Arr('new');Result:='!';end;begin a:=Arr('old');var original:=a;a[0]+=Right;Writeln(original[0],' ',a[0]);end.","old! new\n");
    result("begin for var i:=1 to 5 step 2 do begin Write(i,' ');i+=1;end;Writeln;end.","1 4 7 \n");
    for(const auto& source:{"begin var x:=1;x+=True;end.","begin var x:=1;x/=2;end.","begin var p:=1bi;p/=2;end.","begin var c:char:='a';c+='b';end.","type E=(A,B);begin var x:=A;x+=B;end.","begin const x=1;x+=2;end.","procedure F(const x:integer);begin x+=1;end;begin end.","begin for var i:=1 to 3 do i+=1;end.","begin var l:=Lst(1);l*=2;end.","begin var s:='a';s-=1;end."})compile_error(source,"E_TYPE");
    compile_error("type C=class public x:integer;property Value:integer read x;end;begin var c:=new C;c.Value+=1;end.","E_TYPE");
    compile_error("type C=class public x:integer;property Value:integer write x;end;begin var c:=new C;c.Value+=1;end.","E_TYPE");
    for(const auto& source:{"begin var b:byte:=255;b+=1;end.","begin var x:=MaxInt;x+=1;end.","begin var x:longword:=4294967295;x+=1;end.","begin var x:uint64:=18446744073709551615;x+=1;end."})runtime_error(source,"E_OVERFLOW");
    result("begin var r:=1.0;r/=0;Writeln(r);end.","Infinity\n");runtime_error("begin Writeln(Lst(1)*(-1));end.","E_RANGE");
    runtime_error("begin var l:List<integer>;l+=1;end.","E_NIL");runtime_error("begin var l:=Lst(1);var other:List<integer>;l+=other;end.","E_NIL");
    runtime_error("begin var l:=Lst(1);foreach var x in l do l+=2;end.","E_MODIFIED");
    runtime_error("begin var l:=Lst(1);foreach var x in l do l[0]+=1;end.","E_MODIFIED");
    {
        const auto p=abc::compile("var a:array of integer;count:integer;function Arr1:array of integer;begin Write('A');Inc(count);Result:=if count=1 then nil else a;end;function Index:integer;begin Write('I');Result:=0;end;function Right:integer;begin Write('R');Result:=2;end;begin a:=Arr(1);\nArr1()[Index()]+=Right;end.");std::istringstream in;std::ostringstream out;
        try{abc::execute(p,in,out);require(false,"Expected deferred array nil store");}catch(const abc::Error& e){require(e.code=="E_NIL" && e.location.line==2 && !e.russian.empty(),"Deferred nil store retains operator location and both languages");}require(out.str()=="AIAR","Numeric array store fails only after source read/RHS effects");
    }
    {
        auto program=abc::compile("begin var s:string:='a';s+='b';end.");
        for(unsigned mode=0;mode<3;++mode){auto bad=program;for(auto& op:bad.code)if(op.op==abc::Op::compound_call){if(mode==0)op.operand=999;if(mode==1)op.type=abc::Type::integer;if(mode==2)op.operand=static_cast<std::size_t>(abc::CompoundMethod::text_integer);}error([&]{abc::verify(bad);},"E_BYTECODE");}
        program=abc::compile("begin var a:=Arr(1);a[0]+=2;end.");for(auto& op:program.code)if(op.op==abc::Op::store_index)op.operand=1;error([&]{abc::verify(program);},"E_BYTECODE");
        program=abc::compile("type C=class public x:integer;end;begin var c:=new C;c.x+=1;end.");for(auto& op:program.code)if(op.op==abc::Op::store_field)op.operand=999;error([&]{abc::verify(program);},"E_BYTECODE");
    }
    {
        abc::Program program;abc::Values values{program,100};auto cell=values.cell(abc::Type::string,std::u16string{u"old"});
        const std::array<abc::Value,2> args{cell,std::u16string(1'048'576,u'x')};
        error([&]{(void)abc::compound_invoke(values,abc::Type::string,abc::CompoundMethod::text_add,args,{});},"E_LIMIT");require(abc::string_text(cell->value)==u"old","Failed string compound operation preserves the target");
        const std::array<abc::Value,2> repeat{cell,std::int32_t{1000}};abc::ExecutionOptions options;options.instruction_limit=10;
        error([&]{(void)abc::compound_invoke(values,abc::Type::string,abc::CompoundMethod::text_repeat,repeat,options);},"E_LIMIT");options.instruction_limit=10000;options.cancelled=[] {return true;};
        error([&]{(void)abc::compound_invoke(values,abc::Type::string,abc::CompoundMethod::text_repeat,repeat,options);},"E_CANCELLED");
    }
}

void comparable_ranges() {
    for(const auto& [expression,negative]:std::initializer_list<std::pair<std::string_view,bool>>{
        {"Min(-0.0,0.0)",false},{"Max(-0.0,0.0)",false},{"Min(0.0,-0.0)",true},{"Max(0.0,-0.0)",true},
        {"Min(-0.0,0.0,0.0)",true},{"Max(-0.0,0.0,0.0)",true},{"(-0.0).ClampTop(0.0)",false},{"(-0.0).ClampBottom(0.0)",false},
        {"0.0.ClampTop(-0.0)",true},{"0.0.ClampBottom(-0.0)",true},{"Clamp(-0.0,-0.0,0.0)",true},{"Clamp(-0.0,0.0,0.0)",true}}) {
        const auto program=abc::compile("var answer:real;begin answer:="+std::string(expression)+";end.");
        require(std::signbit(std::get<double>(abc::execute_scalar_constant(program)))==negative,"Real range/min/max zero sign follows source overload");
    }
    result("begin Writeln(InRange(5,1,9),' ',InRange(5,9,1),' ',Between(5,9,1),' ',Between(1,1,9,False));Writeln(Clamp(-2,0,9),' ',Clamp(5,0,9),' ',Clamp(20,0,9));end.","True False True False\n0 5 9\n");
    result("begin Writeln(5.InRange(1,9),' ',5.Between(9,1),' ',1.Between(1,9,False));Writeln((-2).Clamp(0,9),' ',20.ClampTop(9),' ',(-2).ClampBottom(0));Writeln(ClampTop(5,3),' ',ClampBottom(5,8));end.","True True False\n0 9 0\n3 8\n");
    result("begin var value:byte:=5;Writeln(Clamp&<byte>(value,0,3),' ',Between&<byte>(value,0,9),' ',InRange&<byte>(value,0,9));var r:=Clamp(value,byte(0),byte(3));Writeln(r);end.","3 True True\n3\n");
    result("begin var v:uint64:=18446744073709551615;var low:uint64:=18446744073709551614;Writeln(InRange(v,low,v),' ',Between(v,v,low),' ',Clamp(v,low,low));end.","True True 18446744073709551614\n");
    result("begin var a:=1bi shl 1024;Writeln(InRange(a,0bi,a),' ',Between(a,a,0bi,False),' ',Clamp(a+1,a,a)=a);end.","True False True\n");
    result("type E=(A,B,C);begin var v:=Clamp(C,A,B);Writeln(v,' ',InRange(B,A,C),' ',Between(B,C,A,False));Writeln(PABCSystem.Clamp&<E>(C,A,B));end.","B True True\nB\n");
    result("begin Writeln(Clamp(False,False,True),' ',Between(True,False,True),' ',Between(False,False,True,False));Writeln(Clamp('z','a','m'),' ','e'.InRange('a','z'));end.","False True False\nm True\n");
    result("begin Writeln(InRange(1.5,1,2),' ',Clamp(2.5,0,2),' ',Between(2,3.5,1));Writeln(5.Clamp(0.0,3.5),' ',5.ClampTop(3.5));end.","True 2 True\n3.5 3.5\n");
    result("begin var s:string:='é';Writeln(InRange(s,'a','z'),' ',s.InRange('a','z'));Writeln(Between(s,'z','a'),' ',s.Between('z','a'));Writeln(Clamp(s,'a','z'));end.","True False\nTrue False\né\n");
    result("begin var s:string:=nil;Writeln(s.InRange(nil,'abc'),' ',s.Between(nil,'abc'),' ',s.Between(nil,nil,False));var a:string:='abc';Writeln(InRange(a,nil,'z'));end.","True True False\nTrue\n");
    result("var trace:string;function Arg(tag:string;value:integer):integer;begin trace:=trace+tag;Result:=value;end;begin Writeln(Clamp(Arg('x',5),Arg('l',0),Arg('h',3)),' ',trace);trace:='';Writeln(Between(Arg('x',5),Arg('a',9),Arg('b',1)),' ',trace);end.","3 xlh\nTrue xab\n");
    result("function Clamp(a,b,c:integer):integer:=99;begin Writeln(Clamp(5,0,3),' ',PABCSystem.Clamp(5,0,3));var Between:integer->boolean:=x->x=5;Writeln(Between(5),' ',PABCSystem.Between(5,1,9));end.","99 3\nTrue True\n");
    for(const auto source:{"begin Clamp(1,9,0);end.","begin 1.Clamp(9,0);end.","begin Clamp(1.0,9.0,0.0);end.","type E=(A,B);begin Clamp(A,B,A);end.","begin var s:string:='abc';Clamp(s,'z','a');end."})runtime_error(source,"E_RANGE");
    for(const auto source:{"begin var s:string:=nil;InRange(s,'a','z');end.","begin var s:string:='a';Between(s,nil,'z');end.","begin var s:string:=nil;Clamp(s,'a','z');end.","begin var s:string:='abc';Clamp(s,nil,'z');end."})runtime_error(source,"E_NIL");
    for(const auto source:{"begin InRange(1,0);end.","begin Between(1,0,3,1);end.","begin Clamp(1,False,3);end.","type E1=(A,B);E2=(C,D);begin InRange(A,A,D);end.","begin Clamp&<byte>(2,0,256);end.","begin Between&<integer,real>(1,0,2);end.","begin InRange(nil,nil,nil);end."})compile_error(source,source==std::string_view{"begin Clamp&<byte>(2,0,256);end."} ? "E_RANGE" : "E_TYPE");
    compile_error("type R=record x:integer;end;begin var r:R;Clamp(r,r,r);end.","E_UNSUPPORTED");
    for(const auto type:{"byte","shortint","word","smallint","integer","longword","int64","uint64","real","BigInteger"}) {
        const std::string source="begin var x:"+std::string(type)+":=5;var lo:"+type+":=0;var hi:"+type+":=3;var result1:=Clamp(x,lo,hi);Writeln(result1);end.";
        const auto program=abc::compile(source);require(program.locals.back().type==abc::find_type(type==std::string_view{"BigInteger"} ? "biginteger" : type),"Clamp result retains inferred scalar type");result(source,"3\n");
    }
    {
        const auto program=abc::compile("type E=(A,B);begin Writeln(Between(A,A,B));end.");
        for(unsigned mode=0;mode<5;++mode) {
            auto bad=program;for(auto& op:bad.code)if(op.op==abc::Op::comparable_call){
                if(mode==0)op.operand=999;
                if(mode==1)op.type=abc::Type::text_file;
                if(mode==2)op.operand=static_cast<std::size_t>(abc::ComparableMethod::ordinal_between);
                if(mode==3)op.operand=static_cast<std::size_t>(abc::ComparableMethod::clamp_top);
                if(mode==4)op.type=abc::Type::integer;break;
            }
            error([&]{abc::verify(bad);},"E_BYTECODE");
        }
    }
    {
        std::istringstream in;std::ostringstream out;
        const auto program=abc::compile("function Bound(x:integer):integer;begin Writeln(x);Result:=x;end;begin\nClamp(Bound(1),Bound(9),Bound(0));end.");
        try{abc::execute(program,in,out);require(false,"Expected reversed clamp bounds");}
        catch(const abc::Error& e){require(e.code=="E_RANGE" && e.location.line==2 && e.russian=="Минимальное значение не может превышать максимальное","Clamp error is bilingual and located after arguments");}
        require(out.str()=="1\n9\n0\n","Clamp evaluates arguments before rejecting bounds");
    }
    {
        struct Row {const char* a;const char* b;int culture;int ordinal;};
        const Row rows[]={
            {"a","A",-1,1},
            {"A","z",-1,-1},
            {"é","z",-1,1},
            {"é","é",0,1},
            {"ä","z",-1,1},
            {"alpha","beta",-1,-1},
            {"","a",-1,-1},
            {"a","",1,1},
            {"same","same",0,0},
            {"10","2",-1,-1},
            {"abc","abcd",-1,-1},
            {"abcd","abc",1,1},
        };
        abc::Program program;
        for(const auto& row:rows){
            const auto a=abc::from_utf8(row.a),b=abc::from_utf8(row.b);
            const std::array<abc::Value,3> lower{a,b,a},upper{a,a,b};
            const auto check=[&](abc::ComparableMethod method,const auto& arguments){return std::get<bool>(abc::comparable_invoke(program,abc::Type::string,method,arguments,{},{}));};
            require(check(abc::ComparableMethod::in_range,lower)==(row.culture>=0),"Generic lower comparison matches independent en-US API golden");
            require(check(abc::ComparableMethod::in_range,upper)==(row.culture<=0),"Generic upper comparison matches independent en-US API golden");
            require(check(abc::ComparableMethod::ordinal_in_range,lower)==(row.ordinal>=0),"Extension lower comparison matches independent ordinal API golden");
            require(check(abc::ComparableMethod::ordinal_in_range,upper)==(row.ordinal<=0),"Extension upper comparison matches independent ordinal API golden");
        }
        const std::array<abc::Value,3> long_values{std::u16string(1000,u'x'),std::u16string(1000,u'a'),std::u16string(1000,u'z')};
        abc::ExecutionOptions options;options.instruction_limit=1;
        error([&]{(void)abc::comparable_invoke(program,abc::Type::string,abc::ComparableMethod::in_range,long_values,{},options);},"E_LIMIT");
        options.instruction_limit=1000;options.cancelled=[] {return true;};
        error([&]{(void)abc::comparable_invoke(program,abc::Type::string,abc::ComparableMethod::in_range,long_values,{},options);},"E_CANCELLED");
    }
}

void enumerations() {
    result("type State=(Ready,Running,Done);begin var value:State;Writeln(value,' ',Ord(value),' ',State.Done);Inc(value);Writeln(value,' ',Succ(value),' ',Pred(value));end.","Ready 0 Done\nRunning Done Ready\n");
    result("type E=(First,Second,Third);begin Writeln(Ord(Low(E)),' ',Ord(High(E)),' ',Low(E),' ',High(Second));Writeln(default(E),' ',new E);end.","0 2 First Third\nFirst First\n");
    result("type E=(A=5,B=A+1,C=B or 8);begin var value:E;Writeln(value,' ',Ord(A),' ',Ord(B),' ',Ord(C),' ',Ord(High(E)));end.","0 5 6 14 2\n");
    result("const base=4;type E=(A=base,B=A+1);begin Writeln(Ord(A),' ',Ord(B));end.","4 5\n");
    result("type E=(A=1,B=A);begin Writeln(A=B,' ',Ord(B));end.","True 1\n");
    result("type E=(A,B,C);const last:E=C; mask=A or C;begin Writeln(last,' ',Ord(mask));end.","C 2\n");
    result("type E=(A,B,C);begin var value:=E(7);Writeln(value,' ',integer(value),' ',int64(C),' ',smallint(B),' ',byte(C));value:=E(-1);Writeln(value,' ',Ord(value));end.","7 7 2 1 2\n-1 -1\n");
    result("type E=(A,B,C);begin Writeln(Pred(A),' ',Succ(C));var value:=C;Inc(value,2);Writeln(value);Dec(value,5);Writeln(value);end.","-1 3\n4\n-1\n");
    result("type E=(A,B,C);begin Writeln(A<B,' ',C>=B,' ',A<>C,' ',B=B);for var value:=A to C do Write(value,' ');Writeln;for var value:=C downto A do Write(Ord(value));Writeln;end.","True True True True\nA B C \n210\n");
    result("type E=(A,B,C,D,Ee);begin for var value:=A to Ee step 2 do Write(value,' ');Writeln;for var value:=Ee to A step -2 do Write(Ord(value));Writeln;end.","A C Ee \n420\n");
    result("type E=(A,B,C);R=record status:E;end;begin var original:R;original.status:=B;var copied:=original;copied.status:=C;Writeln(original,' ',copied);var values:=Arr(C,A,B);values.Sort;Writeln(values,' ',values.Contains(B),' ',values.JoinToString('|'));end.","(B) (C)\n[A,B,C] True A|B|C\n");
    result("type E=(A,B,C);procedure Next(var value:E);begin Inc(value);end;function Previous(value:E):E:=Pred(value);procedure Show(value:E:=C);begin Writeln(value);end;begin var value:=A;Next(value);Writeln(value,' ',Previous(value));Show;end.","B A\nC\n");
    result("type E=(A,B,C);begin var values:=new E[2];Writeln(values);var list:=new List<E>;list.Add(C);list.Add(A);list.Sort;Writeln(list,' ',list.ToArray,' ',list.First);end.","[A,A]\n[A,C] [A,C] A\n");
    result("uses Collections;type E=(A,B,C);begin var stack:=new Stack<E>;stack.Push(B);Writeln(stack.ToString.Contains('B'));var set1:=new SimpleSet<E>;set1.Add(C);Writeln(set1.Contains(C),' ',set1.ToString.Contains('C'));var map:=new AssocArray<E,string>;map[A]:='alpha';Writeln(map[A],' ',map.ToString.Contains('A'));end.","True\nTrue True\nalpha True\n");
    result("type E=(A,B,C);begin var values:=Seq(A,C);Writeln(values.Where(x->x<>B).ToArray,' ',values.Select(x->Ord(x)).ToArray);Writeln(SeqFill(2,B).ToArray,' ',Rec(A,C));end.","[A,C] [0,2]\n[B,B] (A,C)\n");
    result("type E=(A,B);begin var value:=B;Writeln(value:5,'|',FormatValue(value,4),'|',value.ToString);end.","    B|   B|B\n");
    result("type Цвет=(Красный,Зелёный,Синий);begin Writeln(ЗЕЛЁНЫЙ,' ',Цвет.СИНИЙ,' ',Ord(Красный));end.","Зелёный Синий 0\n");
    result("type [System.FlagsAttribute] Access=(None=0,CanRead=1,CanWrite=2,Both=3,CanExecute=4);begin var rights:=CanRead or CanExecute;Writeln(rights,' ',rights.ToString('D'),' ',rights.ToString('x'));Writeln(rights.HasFlag(CanRead),' ',rights.HasFlag(CanWrite),' ',rights.HasFlag(None));Writeln(rights and Both,' ',rights xor CanRead);end.","CanRead, CanExecute 5 00000005\nTrue False True\nCanRead CanExecute\n");
    result("type E=(Zero=0,A=1,B=2,C=4);begin var value:=A or C;var empty:string:=nil;Writeln(value,'|',value.ToString('F'),'|',value.ToString(''),'|',value.ToString(empty));end.","5|A, C|5|5\n");
    result("type [Flags] E=(Zero=0,A=1,B=2,C=4,Sign=-2147483648,All=-1);begin var value:=Sign or A;Writeln(value,'|',E(-1).ToString('D'),'|',E(-1).ToString('X'));end.","A, Sign|-1|FFFFFFFF\n");
    result("type E1=(A,B);E2=(C,D);begin Writeln(E1(integer(D))=B,' ',E1(D)=B);end.","True True\n");
    result("begin var value:(One,Two);value:=Two;Writeln(value,' ',Ord(value));end.","Two 1\n");
    for(const auto source:{"type E=(A,B);begin var value:E:=1;end.","type E=(A,B);begin var value:integer:=B;end.",
        "type E1=(A,B);E2=(C,D);begin var value:E1:=C;end.","type E1=(A,B);E2=(C,D);begin Writeln(A=C);end.",
        "type E=(A,B);begin var value:E:=nil;end.",
        "type E=(A,B);begin A:=B;end.","type E=(A,B);begin Writeln(A+A);end.","type E=(A,B);begin Writeln(not A);end.",
        "type E=(A=1,B);begin end.","type E=(A=1.5);begin end.","type E=(A=1);begin E(1.5);end.",
        "type E=(A,B);begin A.HasFlag(1);end.","type E=(A,B);begin A.ToString('G','D');end."})compile_error(source,"E_TYPE");
    compile_error("type E=(A,B);begin var value:=if True then A else nil;end.","E_UNSUPPORTED");
    result("type E=(A,B);[Flags] F=(Zero=0,C=1,D=2);begin Writeln((C or D).ToString,' ',B);end.","C, D B\n");
    compile_error("type E=(A,A);begin end.","E_DUPLICATE");
    compile_error("type E=(A=B,B=1);begin end.","E_NAME");
    compile_error("type E=(A=E.B,B=1);begin end.","E_NAME");
    compile_error("type E=(A,B);begin Writeln(E.Missing);end.","E_NAME");
    runtime_error("type E=(A,B);begin A.ToString('bad');end.","E_FORMAT");
    runtime_error("type E=(A,B);begin A.ToString('Q');end.","E_FORMAT");
    runtime_error("type E=(A,B);begin A.HasFlag(nil);end.","E_NIL");
    runtime_error("type E1=(A,B);E2=(C,D);begin A.HasFlag(C);end.","E_TYPE");
    runtime_error("type E=(A);begin var value:=E(MaxInt);Inc(value);end.","E_OVERFLOW");
    {
        abc::Program program;abc::TypeInfo type{"probe",abc::CompoundKind::enumeration,abc::Type::integer,{}};
        type.enum_members={{"zero","Zero",0},{"read","Read",1},{"write","Write",2},{"both","Both",3},{"exec","Exec",4},{"sign","Sign",INT32_MIN},{"all","All",-1}};
        program.types.push_back(type);program.code.push_back({abc::Op::halt,abc::Type::unit,0,{}});const auto owner=static_cast<abc::Type>(64);
        struct Row{bool flags;std::int32_t value;const char *general,*decimal,*hex,*forced;};
        for(const auto& row:std::initializer_list<Row>{
            {false,0,"Zero","0","00000000","Zero"},
            {false,1,"Read","1","00000001","Read"},
            {false,3,"Both","3","00000003","Both"},
            {false,5,"5","5","00000005","Read, Exec"},
            {false,7,"7","7","00000007","Both, Exec"},
            {false,-1,"All","-1","FFFFFFFF","All"},
            {false,-2,"-2","-2","FFFFFFFE","-2"},
            {false,-2147483648,"Sign","-2147483648","80000000","Sign"},
            {false,-2147483645,"-2147483645","-2147483645","80000003","Both, Sign"},
            {true,0,"Zero","0","00000000","Zero"},
            {true,1,"Read","1","00000001","Read"},
            {true,3,"Both","3","00000003","Both"},
            {true,5,"Read, Exec","5","00000005","Read, Exec"},
            {true,7,"Both, Exec","7","00000007","Both, Exec"},
            {true,-1,"All","-1","FFFFFFFF","All"},
            {true,-2,"-2","-2","FFFFFFFE","-2"},
            {true,-2147483648,"Sign","-2147483648","80000000","Sign"},
            {true,-2147483645,"Both, Sign","-2147483645","80000003","Both, Sign"}
        }) {
            program.types[0].enum_flags=row.flags;abc::verify(program);
            const std::array<abc::Value,1> plain{abc::EnumValue{owner,row.value}};
            require(std::get<std::u16string>(abc::enum_invoke(program,owner,abc::EnumMethod::to_string,plain,{}))==abc::from_utf8(row.general),"Enum general text matches independent System.Enum API golden");
            const std::array<const char*,4> formats{"G","D","x","F"},expected{row.general,row.decimal,row.hex,row.forced};
            for(std::size_t i=0;i<formats.size();++i){const std::array<abc::Value,2> args{abc::EnumValue{owner,row.value},abc::from_utf8(formats[i])};require(std::get<std::u16string>(abc::enum_invoke(program,owner,abc::EnumMethod::format,args,{}))==abc::from_utf8(expected[i]),"Enum format matches independent System.Enum API golden");}
        }
    }

    {
        const auto program=abc::compile("type E=(A,B);E2=(C,D);begin var value:=B;Writeln(value.ToString);end.");
        const auto type=program.locals.back().type;
        require(abc::type_info(program,type).kind==abc::CompoundKind::enumeration && std::get<abc::EnumValue>(program.constants.front()).type!=abc::Type::integer,"Enums have nominal metadata and tagged values before execution");
        for(unsigned mode=0;mode<8;++mode) {
            auto bad=program;
            if(mode==0)bad.types[0].enum_members.clear();
            if(mode==1)bad.types[0].element=abc::Type::int64;
            if(mode==2)bad.types[0].enum_members[1].name=bad.types[0].enum_members[0].name;
            if(mode==3)bad.types[0].enum_members[0].text=std::string(1,char(0xff));
            if(mode==4)bad.types[0].fields.push_back({"field",abc::Type::integer,false});
            if(mode==5)for(auto& op:bad.code)if(op.op==abc::Op::enum_call){op.operand=255;break;}
            if(mode==6)for(auto& op:bad.code)if(op.op==abc::Op::enum_call){op.type=abc::Type::integer;break;}
            if(mode==7)for(auto& op:bad.code)if(op.op==abc::Op::push && std::holds_alternative<abc::EnumValue>(bad.constants[op.operand])){std::get<abc::EnumValue>(bad.constants[op.operand]).type=abc::Type::integer;op.type=abc::Type::integer;break;}
            error([&]{abc::verify(bad);},"E_BYTECODE");
        }
        std::istringstream in;std::ostringstream out;
        const auto p=abc::compile("type E1=(A,B);E2=(C,D);function Flag:E2;begin Writeln('argument');Result:=D;end;begin\nA.HasFlag(Flag);\nend.");
        try{abc::execute(p,in,out);require(false,"Expected HasFlag type mismatch");}
        catch(const abc::Error& e){require(e.code=="E_TYPE" && e.location.line==2 && e.russian=="Флаг перечисления должен иметь тот же тип","HasFlag mismatch remains a located bilingual runtime error");}
        require(out.str()=="argument\n","HasFlag evaluates flag arguments before a type mismatch");
    }
}

void language() {
    result("begin Writeln($0,' ',$ff,' ',$ABCDEF,' ',$FADE,' ',$1e2);end.","0 255 11259375 64222 482\n");
    result("begin Writeln($7FFFFFFF,' ',$80000000,' ',$FFFFFFFF);Writeln($7FFFFFFFFFFFFFFF,' ',$8000000000000000,' ',$FFFFFFFFFFFFFFFF);end.","2147483647 2147483648 4294967295\n9223372036854775807 9223372036854775808 18446744073709551615\n");
    result("begin Writeln(-$8000000000000000,' ',-($80000000),' ',-(2147483648));end.","-9223372036854775808 -2147483648 -2147483648\n");
    compile_error("begin Writeln('NEVER');Writeln(-$8000000000000001);end.","E_RANGE");
    compile_error("begin Writeln(-($FFFFFFFFFFFFFFFF));end.","E_RANGE");
    result("begin Writeln(not $FF,' ',not $FFFFFFFF,' ',not $FFFFFFFFFFFFFFFF);Writeln(-$80000000,' ',+$80000000);end.","-256 -4294967296 0\n-2147483648 2147483648\n");
    result("begin Writeln(1_000_000,' ',2_147_483_648,' ',18_446_744_073_709_551_615);Writeln(-2_147_483_648,' ',-9_223_372_036_854_775_808);end.","1000000 2147483648 18446744073709551615\n-2147483648 -9223372036854775808\n");
    result("begin Writeln($FF_FF,' ',$00000000000000000000000000000000FF,' ',1_000bi+1_bi);Writeln(1_2.5_0,' ',1_2e-0_1,' ',1_.2,' ',1_e2,' ',1.2_e1);end.","65535 255 1001\n12.5 1.2 1.2 100 12\n");
    result("const mask=$FF; wide=$1_0000_0000; begin var x:byte:=mask;var u:longword:=$FFFFFFFF;Writeln(x,' ',u,' ',wide,' ',Arr($7FFFFFFF,$80000000));end.","255 4294967295 4294967296 [2147483647,2147483648]\n");
    result("type C=class value:int64:=$FFFFFFFF;end;function F(x:integer:=$10):integer:=x;begin var c:=new C;Writeln(c.value,' ',F,' ',Range($A,$C).ToArray);end.","4294967295 16 [10,11,12]\n");
    for(const auto& [text,type]:std::initializer_list<std::pair<std::string_view,abc::Type>>{
        {"$0",abc::Type::integer},{"$7FFFFFFF",abc::Type::integer},{"$80000000",abc::Type::int64},
        {"$FFFFFFFF",abc::Type::int64},{"$7FFFFFFFFFFFFFFF",abc::Type::int64},{"$8000000000000000",abc::Type::uint64},
        {"$FFFFFFFFFFFFFFFF",abc::Type::uint64},{"-$80000000",abc::Type::integer},{"+$80000000",abc::Type::int64},{"-$8000000000000000",abc::Type::int64},{"-($80000000)",abc::Type::integer},{"-(2147483648)",abc::Type::integer},
        {"-2_147_483_648",abc::Type::integer},{"1_0bi",abc::Type::big_integer},{"1_0.5",abc::Type::real}}) {
        const auto p=abc::compile("begin var x:="+std::string(text)+";end.");
        require(p.locals[0].type==type,"Numeric literal has its source type before execution: "+std::string(text));
    }
    for(const auto text:{"$","$G","$_1","$12__34","$12_","1__0","1_","1.0_","1e2_","1.0e1__2","1__bi"})
        compile_error("begin Writeln("+std::string(text)+");end.","E_SYNTAX");
    for(const auto text:{"$10000000000000000","$1_0000_0000_0000_0000"})
        compile_error("begin Writeln("+std::string(text)+");end.","E_RANGE");
    compile_error("begin var x:integer:=$80000000;end.","E_RANGE");
    compile_error("begin var x:byte:=$100;end.","E_RANGE");
    {
        std::istringstream in;std::ostringstream out;
        try{abc::execute(abc::compile("begin\nWriteln('NEVER');\nWriteln($10000000000000000);\nend."),in,out);require(false,"Expected hexadecimal range error");}
        catch(const abc::Error& e){require(e.code=="E_RANGE" && e.location.line==3 && e.location.column==9 && e.russian=="Шестнадцатеричный литерал находится вне диапазона UInt64","Hexadecimal range error is bilingual and located before execution");}
        require(out.str().empty(),"Invalid numeric literals prevent prior statements from executing");
    }

    result("begin end.", "");
    result("program Demo; begin writeln(1 + 2 * 3); end.", "7\n");
    result("BEGIN var N := 10; n := N + 2; WRITELN(n); END.", "12\n");
    result("var a,b: integer; begin a := 4; b := 5; writeln(a * b); end.", "20\n");
    result("begin var n: int64 := 2147483648; writeln(n + 1); end.", "2147483649\n");
    result("begin writeln(9007199254740993 + 2); end.", "9007199254740995\n");
    result("begin writeln(-2147483648, ' ', -9223372036854775808); end.", "-2147483648 -9223372036854775808\n");
    result("begin var x: real := 3; writeln(x / 2); writeln(5 div 2, ' ', -5 mod 2); end.", "1.5\n2 -1\n");
    result("begin writeln(1.25e2 + 0.5); end.", "125.5\n");
    result("begin writeln(1e-320 <> 0); end.", "True\n");
    result("begin writeln('It''s ' + 'Pascal'); writeln('', true, false); end.", "It's Pascal\nTrueFalse\n");
    result("begin writeln('Привет 🌍'); end.", "Привет 🌍\n");
    result("begin { outer (* inner *) } // line\n writeln(42); end.", "42\n");
    result("\xef\xbb\xbf" "begin\r\nwriteln(1);\r\nend.\r\n", "1\n");
    result("begin if true then writeln('yes') else writeln('no'); end.", "yes\n");
    result("begin if false then writeln('yes') else if true then writeln('no'); end.", "no\n");
    result("begin var i := 1; var total := 0; while i <= 10 do begin total := total + i; i := i + 1; end; writeln(total); end.", "55\n");
    result("begin var n := 1; begin var n := 2; writeln(n); end; writeln(n); end.", "2\n1\n");
    result("begin var i := 0; while i < 2 do begin var n: integer; n := n + 1; writeln(n); i := i + 1; end; end.", "1\n1\n");
    result("begin writeln(false and (1 div 0 = 0)); writeln(true or (1 div 0 = 0)); end.", "False\nTrue\n");
    result("begin writeln(not false, ' ', (2 < 3) and (4 >= 4), ' ', 'a' <> 'b'); end.", "True True True\n");
    result("begin var n: integer; readln(n); writeln(n * 2); end.", "42\n", " +21 \r\n");
    result("begin var s: string; readln(s); writeln(s); end.", "Привет мир\n", "Привет мир\n");
    result("begin var b: boolean; readln(b); writeln(not b); end.", "False\n", "TRUE\n");

    compile_error("begin var n := 10; n := 'text'; end.", "E_TYPE");
    compile_error("begin writeln('must not run'); if false then begin var n := 1; n := 'bad'; end; end.", "E_TYPE");
    compile_error("begin if false then writeln(missing); end.", "E_NAME");
    compile_error("begin var n := 1; var N := 2; end.", "E_DUPLICATE");
    compile_error("begin begin var n := 1; end; writeln(n); end.", "E_NAME");
    compile_error("begin if true then var n := 1; writeln(n); end.", "E_NAME");
    compile_error("begin if 1 then writeln(1); end.", "E_TYPE");
    compile_error("begin var n: integer := 2147483648; end.", "E_RANGE");
    compile_error("begin var x := 2.5 div 2; end.", "E_TYPE");
    compile_error("begin var a: bigint; end.", "E_UNSUPPORTED");
    result("begin writeln(9223372036854775808); end.","9223372036854775808\n");
    compile_error("begin writeln(18446744073709551616); end.", "E_RANGE");
    compile_error("begin writeln(1e9999); end.", "E_RANGE");
    compile_error("begin writeln(1e-9999); end.", "E_RANGE");
    compile_error("begin writeln(1e); end.", "E_SYNTAX");
    compile_error("begin writeln('abc); end.", "E_SYNTAX");
    compile_error("begin (* comment", "E_SYNTAX");
    compile_error("begin {$Q-} writeln(1); end.", "E_UNSUPPORTED");
    compile_error("begin end. writeln(1)", "E_SYNTAX");
    compile_error("begin writeln('\xc0\xaf'); end.", "E_ENCODING");
    compile_error(std::string(1'048'577, ' '), "E_LIMIT");
    compile_error("begin writeln(" + std::string(300, '(') + "1" + std::string(300, ')') + "); end.", "E_LIMIT");
    std::string long_expression = "begin writeln(1";
    for (int i = 0; i < 300; ++i) long_expression += "+1";
    compile_error(long_expression + "); end.", "E_LIMIT");

    try { (void)abc::compile("begin\nvar x := 1;\nx := 'bad';\nend."); }
    catch (const abc::Error& caught) { require(caught.location.line == 3, "Diagnostic points to assignment source line"); }
}

void nullable_strings() {
    result("begin var s:string:=nil; writeln('[',s,'] ',s=nil,' ',s='',' ',s='nil'); end.","[nil] True False False\n");
    result("begin var s:string:=nil; writeln(s<'',' ',s<='',' ',s>'',' ',s>='',' ',''>s,' ',''<>s); end.","True True False False True True\n");
    result("begin var s:string:=nil; writeln('[',s+'','] [','x'+s,'] [',nil+'x','] [',Concat(nil,nil),']'); end.","[] [x] [x] []\n");
    result("begin var s:string:=nil; writeln(Length(s),' [',Copy(s,1,2),'] [',LeftStr(s,2),'] [',RightStr(s,2),'] ',CompareStr(s,''),' ',CompareStr('',nil)); end.","0 [] [] [] 0 0\n");
    result("begin writeln(Pos(nil,nil),' ',LastPos(nil,nil),' ',Pos('',nil,0),' ',LastPos(nil,'abc',-1)); end.","0 0 0 0\n");
    result("begin writeln(StrToInt64(nil),' ',StrToReal(nil),' ',StrToFloat(nil,'.'),' ',FileExists(nil)); end.","0 0 0 False\n");
    result("begin var s:string:=nil; Delete(s,1,2); writeln(s=nil); Insert(nil,s,1); writeln(s=nil,' [',s,']'); s:=nil; SetLength(s,2); writeln('[',s,']'); end.","True\nFalse []\n[  ]\n");
    result("type Rec=record s:string; end; function F:string; begin end; begin var s:string; var r:Rec; var a:=new string[1]; writeln(s=nil,' ',r.s=nil,' ',a[0]=nil,' ',F=nil); end.","False False False False\n");
    result("begin var a:=new string[1]; SetLength(a,3); var b:array of string; SetLength(b,1); writeln(a[1]=nil,' ',b[0]=nil); end.","False False\n");
    result("uses Collections; begin var m:=new AssocArray<string,string>; writeln(m['absent'],' ',m['absent']=nil,' [',m.ToString,']'); m[nil]:='null'; m['']:='empty'; writeln(m[nil],' ',m['']); end.","nil True []\nnull empty\n");
    result("uses Collections; type Rec=record s:string; end; begin var m:=new AssocArray<string,Rec>; var r:=m['x']; writeln(r.s=nil); var d:=new DynArray<Rec>(1); r:=d[0]; writeln(r.s=nil); end.","True\nTrue\n");
    result("uses Collections; begin var d:=new DynArray<string>(1); writeln(d[0]=nil); d[0]:='kept'; d.Resize(0); d.Resize(1); writeln(d[0]); d.Resize(8); writeln(d[1]=nil); end.","True\nkept\nTrue\n");
    result("uses Collections; begin var q:=new Queue<string>; q.Enqueue(nil); writeln('[',q.ToString,'] ',q.Top=nil); var s:=new SimpleSet<string>; s.Add(nil); s.Add(''); s.Add(nil); writeln(s.Contains(nil),' ',s.Contains('')); s.Remove(nil); writeln(s.Contains(nil),' ',s.Contains('')); end.","[ ] True\nTrue True\nFalse True\n");
    result("begin var a:=Arr(nil,'b','','a'); Sort(a); writeln('[',a[0],'] [',a[1],'] ',a[2],' ',a[3]); SortDescending(a); writeln(a[0],' ',a[1],' [',a[2],'] [',a[3],']'); end.","[nil] [] a b\nb a [] [nil]\n");
    result("begin var l:=new List<string>; l.Add(nil); writeln(l.Contains(nil),' ',l.Contains('')); l.Add(''); writeln(l.Contains('')); end.","True False\nTrue\n");
    result("function F(s:string):string; begin Result:=s; end; procedure P(var s:string); begin s:=nil; end; begin var s:string:='x'; P(s); writeln(F(s)=nil); var a:=new string[1]; a[0]:='x'; P(a[0]); writeln(a[0]=nil); end.","True\nTrue\n");
    for (auto source : {"begin writeln(Trim(nil)); end.", "begin writeln(TrimLeft(nil)); end.",
         "begin writeln(TrimRight(nil)); end.", "begin writeln(ReverseString(nil)); end.",
         "begin writeln(ReverseString(nil,1,0)); end.", "begin writeln(StrToInt(nil)); end.",
         "begin writeln(Pos('x',nil)); end.", "begin writeln(LastPos('x',nil,1)); end.",
         "uses Collections; begin var s:=new Stack<string>; s.Push(nil); writeln(s.ToString); end.",
         "uses Collections; begin var d:=new DynArray<string>(1); writeln(d.ToString); end.",
         "uses Collections; begin var s:=new SimpleSet<string>; s.Add(nil); s.Print; end.",
         "uses Collections; begin var m:=new AssocArray<string,string>; m['x']:=nil; m.Println; end.",
         "uses Collections; begin var l:=new LinkedList<string>; l.AddLast(nil); writeln(l.ToString); end."})
        runtime_error(source,"E_NIL");
    runtime_error("begin Writeln(ReadAllText(nil)); end.","E_IO");
    runtime_error("begin WriteAllText(nil,'x'); end.","E_IO");
    runtime_error("begin Writeln(StrToReal(nil,'')); end.","E_RANGE");
    compile_error("begin var s:string:=nil; var n:integer:=s; end.","E_TYPE");
    compile_error("begin var n:=nil; end.","E_TYPE");
    compile_error("begin var a:=Arr(nil,nil); end.","E_TYPE");
    compile_error("begin var a:=Arr(nil,1); end.","E_TYPE");
    auto program=abc::compile("begin var s:string:=nil; writeln(s); end.");
    require(abc::value_type(abc::NilString{})==abc::Type::string,"Null string retains its static string type");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::push && instruction.type==abc::Type::string) { instruction.type=abc::Type::integer; break; }
    error([&] { abc::verify(program); },"E_BYTECODE");
    try { (void)run("begin\n var s:string:=nil;\n Writeln(Trim(s));\nend."); require(false,"Expected null string failure"); }
    catch (const abc::Error& caught) {
        require(caught.code=="E_NIL" && caught.location.line==3 && !caught.russian.empty(),"Null string error retains source line and both languages");
    }
}

void structured_loops() {
    result("begin for var i:=1 to 5 step 2 do Write(i);Writeln;for var i:=5 to 1 step -2 do Write(i);Writeln;for var c:='5' to '2' step -2 do Write(c);Writeln;end.","135\n531\n53\n");
    result("begin var i:=99;for i:=1 to 0 step 1 do Write('bad');Writeln(i);for i:=0 to 1 step -1 do Write('bad');Writeln(i);for i:=1 to 6 step 2 do Write(i);Writeln(' ',i);for i:=6 to 1 step -2 do Write(i);Writeln(' ',i);end.","1\n0\n135 5\n642 2\n");
    result("begin var i:=0;for i:=1 to 7 step 2 do begin if i=3 then continue;Write(i);end;Writeln(' ',i);for i:=1 to 7 step 2 do begin Write(i);if i=3 then break;end;Writeln(' ',i);end.","157 7\n13 3\n");
    result("begin var i:=0;for i:=1 to 5 step 2 do begin Write(i,' ');Inc(i,10);end;Writeln(i);end.","1 13 25 35\n");
    result("begin var h:=2;var last:=5;for var i:=1 to last step h do begin Write(i);h:=100;last:=0;end;Writeln(' ',h,' ',last);end.","135 100 0\n");
    result("function Mark(c:char;v:integer):integer;begin Write(c);Result:=v;end;begin var i:=99;for i:=Mark('A',1) to Mark('B',5) step Mark('H',2) do Write(i);Writeln(' ',i);end.","ABH135 5\n");
    result("var i:integer;function Start:integer;begin Write('A',i,' ');i:=11;Result:=1;end;function Finish:integer;begin Write('B',i,' ');Result:=5;end;function Step:integer;begin Write('H',i,' ');Result:=2;end;begin i:=99;for i:=Start to Finish step Step do Write(i);Writeln(' ',i);end.","A99 B11 H11 135 5\n");
    result("var i:integer;procedure P;begin for i:=1 to 5 step 2 do Write(i);end;begin P;Writeln(' ',i);end.","135 5\n");
    result("procedure P(var i:integer);begin for i:=1 to 5 step 2 do Write(i);end;begin var i:=99;P(i);Writeln(' ',i);end.","135 5\n");
    result("function P:integer;begin for Result:=1 to 5 step 2 do ;end;begin Writeln(P);end.","5\n");
    result("function Ord(x:integer):integer;begin Result:=99;end;begin for var i:=1 to 5 step 2 do Write(i);Writeln;end.","135\n");
    result("begin for var i:int64:=1 to 5 step 2 do Write(i);Writeln;for var c:=#65535 to #0 step -65535 do Write(Ord(c),' ');Writeln;end.","135\n65535 0 \n");
    result("begin for var b:=byte(250) to byte(255) step 2 do Write(b,' ');for var s:=shortint(-128) to shortint(-124) step 2 do Write(s,' ');Writeln;end.","250 252 254 -128 -126 -124 \n");
    result("begin for var i:=1 to 3 step 2 do for var i:=4 to 2 step -2 do begin if i=4 then continue;Write(i);end;Writeln;end.","22\n");
    result("type F=()->integer;begin var a:=new List<F>;for var i:=1 to 5 step 2 do a.Add(()->i);Writeln(a[0](),' ',a[1](),' ',a[2]());end.","5 5 5\n");
    result("type F=()->integer;begin var a:=new List<F>;for var k:=1 to 2 do for var i:=k to k step 1 do a.Add(()->i);Writeln(a[0](),' ',a[1]());end.","1 2\n");
    result("begin var s:=SeqGen(2,n->begin var total:=0;for var i:=1 to 5 step 2 do total:=total+i;Result:=total+n;end);Writeln(s.ToArray);end.","[9,10]\n");
    compile_error("begin for var i:uint64:=1 to 5 step 2 do ;end.","E_TYPE");
    result("begin for var i:=MaxInt-1 to MaxInt step 1 do Write(i,' ');Writeln;for var i:=-2147483648 to -2147483648 step 1 do Writeln(i);end.","2147483646 2147483647 \n-2147483648\n");
    for(const auto step:{"0","(0)","$0","0_0"})compile_error("begin Writeln('NEVER');for var i:=1 to 2 step "+std::string(step)+" do ;end.","E_RANGE");
    for(const auto step:{"+0","-0","1-1","integer(0)"})runtime_error("begin for var i:=1 to 2 step "+std::string(step)+" do ;end.","E_RANGE");
    runtime_error("begin var h:=0;for var i:=1 to 2 step h do ;end.","E_RANGE");
    runtime_error("const h=0;begin for var i:=1 to 2 step h do ;end.","E_RANGE");
    compile_error("begin for var i:=5 downto 1 step -2 do ;end.","E_SYNTAX");
    compile_error("begin for var i:=1 to 5 step 1.5 do ;end.","E_TYPE");
    compile_error("begin for var i:=1 to 5 step 'x' do ;end.","E_TYPE");
    compile_error("begin for var i:=1 to 2 do for i:=1 to 2 step 1 do ;end.","E_TYPE");
    compile_error("procedure P(const i:integer);begin for i:=1 to 2 step 1 do ;end;begin end.","E_TYPE");
    compile_error("begin for var i:=1 to 2 step 1 do ;Writeln(i);end.","E_NAME");
    // The source hidden for counter starts at integer(1), so an int64 count cannot bind its upper limit.
    compile_error("begin for var i:=int64(1) to int64(5) step 2 do ;end.","E_TYPE");
    runtime_error("begin for var i:=0 to MaxInt step 1 do break;end.","E_OVERFLOW");
    runtime_error("begin for var i:=0 to -2147483648 step -1 do break;end.","E_OVERFLOW");
    {
        const auto p=abc::compile("begin var h:=2;for var i:=1 to 5 step h do Write(i);end.");
        require(std::any_of(p.code.begin(),p.code.end(),[](const auto& op){return op.op==abc::Op::for_step_check && op.type==abc::Type::integer;}),"For step has a verified integer guard before execution");
        for(unsigned mode=0;mode<3;++mode) {
            auto bad=p;
            for(std::size_t i=0;i<bad.code.size();++i)if(bad.code[i].op==abc::Op::for_step_check) {
                if(mode==0)bad.code[i].type=abc::Type::int64;
                if(mode==1)bad.code[i].operand=1;
                if(mode==2){bad.constants.push_back(1.0);bad.code[i-1]={abc::Op::push,abc::Type::real,bad.constants.size()-1,{}};}
                break;
            }
            error([&]{abc::verify(bad);},"E_BYTECODE");
        }
        std::istringstream in;std::ostringstream out;
        const auto program=abc::compile("begin\nWriteln('before');\nvar h:=0;\nfor var i:=1 to 2 step h do ;\nend.");
        try{abc::execute(program,in,out);require(false,"Expected dynamic zero-step error");}
        catch(const abc::Error& e){require(e.code=="E_RANGE" && e.location.line==4 && e.russian=="Шаг цикла не может быть равен нулю","Dynamic loop step error retains both languages and source location");}
        require(out.str()=="before\n","Dynamic zero-step guard runs after preceding statements");
    }

    result("begin var sum:=0; for var i:=1 to 10 do sum:=sum+i; Writeln(sum); end.","55\n");
    result("begin for var i:=3 downto 1 do Write(i); Writeln; end.","321\n");
    result("begin var i:integer; for i:=1 to 3 do Write(i); Writeln(' ',i); for i:=7 to 2 do Write('bad'); Writeln(i); for i:=0 downto 2 do Write('bad'); Writeln(i); end.","123 3\n7\n0\n");
    result("begin var n:=3; var count:=0; for var i:=1 to n do begin n:=99; Inc(count); end; Writeln(count); end.","3\n");
    result("function Start:integer; begin Write('S'); Result:=1; end; function Finish:integer; begin Write('F'); Result:=2; end; begin for var i:=Start to Finish do Write(i); Write('|'); var j:integer; for j:=Start to Finish do Write(j); Writeln; end.","SF12|FS12\n");
    result("begin var i:=8; for var i:=i to i+1 do Write(i); Writeln(' ',i); for j:integer:=2 to j+2 do Write(j); Writeln; end.","89 8\n234\n");
    result("type Index=int64; begin for var i:Index:=2147483648 to 2147483650 do Writeln(i); end.","2147483648\n2147483649\n2147483650\n");
    result("begin for var i:=MaxInt-1 to MaxInt do Writeln(i); for var i:integer:=-2147483648 downto -2147483648 do begin Writeln(i); continue; end; end.","2147483646\n2147483647\n-2147483648\n");
    result("begin for var i:int64:=MaxInt64-1 to MaxInt64 do begin Writeln(i); continue; end; for var i:=-9223372036854775808 downto -9223372036854775808 do Writeln(i); end.","9223372036854775806\n9223372036854775807\n-9223372036854775808\n");
    result("begin for var i:=1 to 3 do begin for var j:=3 downto 1 do begin if j=2 then continue; Write(i,j,' '); end; end; Writeln; end.","13 11 23 21 33 31 \n");
    result("begin var n:=0; for var i:=1 to 3 do begin for var j:=1 to 5 do begin if j=3 then break; Inc(n); end; end; Writeln(n); end.","6\n");
    result("begin var i:=0; var sum:=0; while i<5 do begin Inc(i); if i mod 2=0 then continue; sum:=sum+i; end; Writeln(sum); while true do begin Inc(i); break; end; Writeln(i); end.","9\n6\n");
    result("begin var n:=0; repeat Inc(n); until true; Writeln(n); repeat Inc(n); until n=4; Writeln(n); repeat until true; end.","1\n4\n");
    result("var n,calls:integer; function Done:boolean; begin Inc(calls); Result:=n>=3; end; begin repeat Inc(n); continue; until Done; Writeln(n,' ',calls); end.","3 3\n");
    result("begin var n:=0; repeat Inc(n); if n=2 then break; until false; Writeln(n); repeat var m:=0; repeat Inc(m); until m=2; Inc(n); until n=4; Writeln(n); end.","2\n4\n");
    result("begin var n:=0; repeat Inc(n); var x:=n; until x=3; Writeln(n); end.","3\n");
    result("begin var n:=0; for var i:=1 to 3 do begin repeat Inc(n); break; until false; if i=2 then continue; Write(i); end; Writeln(' ',n); end.","13 3\n");
    result("begin var n:=0; for var i:=1 to 2 do begin var x:integer; Inc(x); Write(x); end; repeat var x:integer; Inc(x); Inc(n); Write(x); until n=2; Writeln; end.","1111\n");
    result("function Find(n:integer):integer; begin for var i:=1 to n do if i=3 then Exit(i); end; function Once:integer; begin repeat Exit(7); until false; end; begin Writeln(Find(5),' ',Find(1),' ',Once); end.","3 0 7\n");
    result("function Sum(n:integer):integer; begin for var i:=1 to n do Result:=Result+i; end; function Recur(n:integer):integer; begin Result:=1; for var i:=1 to n do Result:=Result+Recur(i-1); end; begin Writeln(Sum(5),' ',Recur(4)); end.","15 16\n");
    result("procedure Count(var n:integer); begin for n:=1 to 3 do Write(n); end; begin var n:=0; Count(n); Writeln(' ',n); end.","123 3\n");
    result("begin for var i:=1 to 2 do for var i:=1 to 2 do Write(i); Writeln; end.","1212\n");
    result("begin for var i:=1 to 3 do ; var n:=0; while n<1 do Inc(n); Writeln(n); end.","1\n");
    for (const auto* source:{"begin for var i:=1 to 2 do i:=9; end.","begin for var i:=1 to 2 do Inc(i); end.",
        "begin for var i:=1 to 2 do Dec(i); end.","begin for var i:=1 to 2 do Readln(i); end.",
        "begin var f:Text; for var i:=1 to 2 do Read(f,i); end.",
        "procedure P(var n:integer); begin Inc(n); end; begin for var i:=1 to 2 do P(i); end.",
        "begin var i:=0; for i:=1 to 2 do for i:=1 to 2 do Write(i); end.",
        "begin for var i:=1.5 to 2 do Write(i); end.",
        "begin var i:real; for i:=1 to 2 do Write(i); end.",
        "begin for var i:=1 to 1.5 do Write(i); end.","begin for var i:=1 to 2 do if true then i:=0; end.",
        "begin repeat until 1; end.","begin repeat until 'yes'; end.",
        "var i:integer; procedure P; begin for i:=1 to 2 do Write(i); end; begin P; end."}) compile_error(source,"E_TYPE");
    compile_error("begin for var i:=1 to 2 do Write(i); Writeln(i); end.","E_NAME");
    compile_error("begin for var i:=1 to 2147483648 do Write(i); end.","E_RANGE");
    compile_error("begin repeat var n:=1; until n=1; Writeln(n); end.","E_NAME");
    compile_error("begin for i:=1 to 2 do Write(i); end.","E_NAME");
    result("begin for var i:=1 to 3 step 2 do Write(i); end.","13");
    compile_error("function F:integer; begin for Result:=1 to 3 do Write(Result); end; begin end.","E_UNSUPPORTED");
    for (const auto* source:{"begin break; end.","begin continue; end.","begin if true then break; end.",
        "procedure P; begin continue; end; begin while true do P; end.",
        "begin for var i:=1 2 do Write(i); end.","begin repeat Write(1); end.","begin repeat Write(1) Write(2); until true; end."}) compile_error(source,"E_SYNTAX");
    abc::ExecutionOptions limits; limits.instruction_limit=100;
    error([&]{(void)run("begin repeat continue; until false; end.","",limits);},"E_LIMIT");
    error([&]{(void)run("begin for var i:int64:=1 to MaxInt64 do continue; end.","",limits);},"E_LIMIT");
    limits={}; int polls=0; limits.cancelled=[&]{return ++polls>30;};
    error([&]{(void)run("begin repeat until false; end.","",limits);},"E_CANCELLED");
    limits={}; limits.output_limit=4;
    error([&]{(void)run("begin for var i:=1 to 8 do Write(i); end.","",limits);},"E_LIMIT");
    limits={}; limits.allocation_limit=1;
    error([&]{(void)run("begin for var i:=1 to 1 do Write(i); end.","",limits);},"E_LIMIT");
    auto program=abc::compile("begin for var i:int64:=1 to 3 do if i=2 then continue; end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::jump) { instruction.operand=program.code.size(); break; }
    error([&]{abc::verify(program);},"E_BYTECODE");
    std::istringstream input; std::ostringstream output;
    error([&]{abc::execute(abc::compile("begin Writeln('must not run'); for var i:=1 to 2 do Inc(i); end."),input,output);},"E_TYPE");
    require(output.str().empty(),"Readonly for controls are checked before any output");
    try { (void)run("begin\n repeat\n Writeln(1 div 0);\n until true;\nend."); require(false,"Expected repeat runtime error"); }
    catch (const abc::Error& caught) {
        require(caught.code=="E_DIV_ZERO" && caught.location.line==3 && caught.russian=="Деление на ноль", "Loop body errors retain source line and both languages");
    }
}

void foreach_loops() {
    result("begin var sum:=0; foreach var x in Arr(1,2,3,4) do sum:=sum+x; Writeln(sum); end.","10\n");
    result("begin var x:=99; foreach x in Arr(1,2,3) do Write(x); Writeln(' ',x); foreach x in new integer[0] do Write('bad'); Writeln(x); end.","123 3\n3\n");
    result("begin foreach var x:int64 in Arr(1,2) do Write(x,' '); foreach x:real in Arr(3,4) do Write(x,' '); Writeln; end.","1 2 3 4 \n");
    result("begin var x:=9; foreach var x in Arr(x,x+1) do Write(x,' '); Writeln(x); end.","9 10 9\n");
    result("begin foreach var x in Arr(true,false) do Writeln(x); foreach var s in Arr(nil,'текст','') do Writeln('[',s,']'); end.","True\nFalse\n[nil]\n[текст]\n[]\n");
    result("begin var a:=Arr(1,2,3); foreach var x in a do begin Write(x); if x=1 then a[1]:=9; end; Writeln; end.","193\n");
    result("begin var a:=Arr(1,2,3); foreach var x in a do begin Write(x); a:=Arr(99); end; Writeln(' ',a[0]); end.","123 99\n");
    result("begin var a:=Arr(1,2,3); foreach var x in a do begin Write(x); SetLength(a,0); end; Writeln(' ',Length(a)); end.","123 0\n");
    result("begin var a:=new integer[0]; foreach var x in a do Write('bad'); Writeln('empty'); end.","empty\n");
    result("begin var l:=new List<integer>; l.Add(1); l.Add(2); l.Add(3); foreach var x in l do Write(x); Writeln; end.","123\n");
    result("begin var l:=new List<integer>; foreach var x in l do Write('bad'); Writeln(l.Count); end.","0\n");
    result("begin var l:=new List<integer>; l.Add(1); l.Add(2); foreach var x in l do begin Write(x); l:=new List<integer>; end; Writeln(' ',l.Count); end.","12 0\n");
    result("var calls:integer; function Source:array of integer; begin Inc(calls); Result:=Arr(1,2,3); end; begin foreach var x in Source do Write(x); Writeln(' ',calls); end.","123 1\n");
    result("var calls:integer; function Source:List<integer>; begin Inc(calls); Result:=new List<integer>; Result.Add(7); Result.Add(8); end; begin foreach var x in Source do Write(x); Writeln(' ',calls); end.","78 1\n");
    result("begin foreach var i in Arr(1,2) do foreach var j in Arr(3,4) do Write(i,j,' '); Writeln; foreach var i in Arr(1,2) do foreach var i in Arr(5,6) do Write(i); Writeln; end.","13 14 23 24 \n5656\n");
    result("begin var n:=0; foreach var x in Arr(1,2,3,4,5) do begin if x mod 2=0 then continue; if x>3 then break; n:=n+x; end; Writeln(n); end.","4\n");
    result("begin var n:=0; for var i:=1 to 2 do begin foreach var x in Arr(1,2,3) do begin if x=2 then break; Inc(n); end; end; repeat foreach var x in Arr(1,2) do begin Inc(n); continue; end; until n=4; Writeln(n); end.","4\n");
    result("function Sum(a:array of integer):integer; begin foreach var x in a do Result:=Result+x; end; function Recur(n:integer):integer; begin if n=0 then Exit(0); foreach var x in Arr(n) do Result:=x+Recur(n-1); end; begin Writeln(Sum(Arr(4,5)),' ',Recur(4)); end.","9 10\n");
    result("function Find:integer; begin foreach var x in Arr(1,2,3) do if x=2 then Exit(x); end; begin Writeln(Find); end.","2\n");
    result("type Point=record x:integer; end; begin var p:Point; p.x:=3; var a:=Arr(p,p); foreach var item in a do begin var editable:=item; editable.x:=99; Writeln(item.x); a[1].x:=7; end; Writeln(a[0].x,' ',a[1].x); end.","3\n7\n3 7\n");
    result("type P=record x:integer; end; begin var p:P; p.x:=3; var l:=new List<P>; l.Add(p); foreach var item in l do begin var editable:=item; editable.x:=99; Writeln(item.x); end; Writeln(l[0].x); end.","3\n3\n");
    result("begin var row:=Arr(1); var a:=Arr&<array of integer>(row); foreach var item in a do item[0]:=9; Writeln(row[0]); end.","9\n");
    result("begin var inner:=new List<integer>; var outer:=new List<List<integer>>; outer.Add(inner); foreach var item in outer do begin item.Add(7); item[0]:=8; end; Writeln(inner[0]); end.","8\n");
    result("uses Collections; begin var node:=new SingleNode<integer>(1,nil); foreach var item in Arr(node) do item.Data:=7; Writeln(node.Data); end.","7\n");
    result("procedure Sum(var total:integer; a:array of integer); begin var x:integer; foreach x in a do total:=total+x; end; begin var n:=0; Sum(n,Arr(1,2,3)); Writeln(n); end.","6\n");
    result("begin var l:=new List<integer>; l.Add(1); foreach var x in l do begin l.Add(2); break; end; Writeln(l.Count); end.","2\n");
    result("function F(l:List<integer>):integer; begin foreach var x in l do begin l.Clear; Exit(x); end; end; begin var l:=new List<integer>; l.Add(7); Writeln(F(l),' ',l.Count); end.","7 0\n");
    for (const auto* operation:{"l.Add(2)","l.RemoveAt(0)","l.Clear","l[0]:=l[0]","Inc(l[0])","Sort(l)","FillByValue(l,9)"})
        runtime_error(std::string("begin var l:=new List<integer>; l.Add(1); foreach var x in l do ")+operation+"; end.","E_MODIFIED");
    runtime_error("begin var l:=new List<integer>; l.Add(1); var alias:=l; foreach var x in l do begin alias.Clear; continue; end; end.","E_MODIFIED");
    runtime_error("begin var l:=new List<string>; l.Add('x'); foreach var s in l do SetLength(l[0],2); end.","E_MODIFIED");
    runtime_error("begin var l:=new List<array of integer>; l.Add(Arr(1)); foreach var item in l do SetLength(l[0],2); end.","E_MODIFIED");
    runtime_error("type P=record x:integer; end; begin var l:=new List<P>; var p:P; l.Add(p); foreach var item in l do l[0].x:=7; end.","E_MODIFIED");
    error([&]{(void)run("begin var l:=new List<integer>; l.Add(1); foreach var x in l do Readln(l[0]); end.","9\n");},"E_MODIFIED");
    runtime_error("begin var a:array of integer; foreach var x in a do Write(x); end.","E_NIL");
    runtime_error("begin var l:List<integer>; foreach var x in l do Write(x); end.","E_NIL");
    result("begin foreach var x:integer in Arr(2147483648) do Write(x); end.","-2147483648");
    result("begin foreach var b:byte in Arr(word(257)) do Write(b); end.","1");
    for (const auto* source:{"begin foreach var x in Arr(1,2) do x:=9; end.","begin foreach var x in Arr(1,2) do Inc(x); end.",
        "begin foreach var x in Arr(1) do Readln(x); end.",
        "procedure P(var n:integer); begin end; begin foreach var x in Arr(1) do P(x); end.",
        "begin var s:string; foreach s in Arr(1) do Write(s); end.",
        "begin foreach var x in Arr(1) do foreach x in Arr(2) do Write(x); end.",
        "begin foreach var x in Arr(1) do for x:=1 to 2 do Write(x); end.",
        "begin for var x:=1 to 2 do foreach x in Arr(1) do Write(x); end.",
        "begin foreach var row in Arr&<array of integer>(Arr(1)) do row:=Arr(2); end.",
        "type P=record x:integer; end; begin foreach var p in new P[1] do p.x:=7; end.",
        "var x:integer; procedure P; begin foreach x in Arr(1) do Write(x); end; begin P; end."}) compile_error(source,"E_TYPE");
    compile_error("begin foreach x in Arr(1) do Write(x); end.","E_NAME");
    compile_error("begin foreach var x in Arr(1) do Write(x); Writeln(x); end.","E_NAME");
    for (const auto* source:{"begin foreach var x in 1 do Write(x); end.",
        "begin foreach var x in nil do Write(x); end.",
        "uses Collections; begin foreach var x in new Stack<integer> do Write(x); end.",
        "uses Collections; begin foreach var x in new DynArray<integer> do Write(x); end."}) compile_error(source,"E_UNSUPPORTED");
    compile_error("begin foreach var (x,y) in Arr(1) do Write(x); end.","E_TYPE");
    compile_error("begin foreach var (x,y,z) in Arr((1,2)) do Write(x); end.","E_TYPE");
    compile_error("begin foreach var x in Arr(1) index i do i:=5; end.","E_TYPE");
    compile_error("begin foreach var x in Arr(1) index i do Write(x); Write(i); end.","E_NAME");
    abc::ExecutionOptions limits; limits.instruction_limit=60;
    error([&]{(void)run("begin foreach var x in new integer[100] do continue; end.","",limits);},"E_LIMIT");
    limits={}; int polls=0; limits.cancelled=[&]{return ++polls>30;};
    error([&]{(void)run("begin foreach var x in new integer[100] do continue; end.","",limits);},"E_CANCELLED");
    limits={}; limits.allocation_limit=3;
    error([&]{(void)run("begin foreach var x in Arr(1) do Write(x); end.","",limits);},"E_LIMIT");
    auto program=abc::compile("begin foreach var x in Arr(1) do Write(x); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::iteration_check) instruction.operand=1;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin foreach var x in Arr(1) do Write(x); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::iteration_version) instruction.type=abc::Type::integer;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin foreach var x in Arr(1) do Write(x); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::iteration_check) instruction.op=abc::Op::iteration_version;
    error([&]{abc::verify(program);},"E_BYTECODE");
    std::istringstream input; std::ostringstream output;
    error([&]{abc::execute(abc::compile("begin Writeln('must not run'); foreach var x in Arr(1) do Inc(x); end."),input,output);},"E_TYPE");
    require(output.str().empty(),"Foreach variable types and readonly status are checked before output");
    try { (void)run("begin\n var l:=new List<integer>; l.Add(1);\n foreach var x in l do l.Clear;\nend."); require(false,"Expected modified list diagnostic"); }
    catch (const abc::Error& caught) {
        require(caught.code=="E_MODIFIED" && caught.location.line==3 && caught.russian=="Коллекция изменена во время перебора",
            "Modified List foreach error carries both languages and source position");
    }
}

void arithmetic() {
    for (const auto& source : {
        "begin writeln(2147483647 + 1); end.",
        "begin writeln(-2147483648 - 1); end.",
        "begin writeln(2147483647 * 2); end.",
        "begin var n := -2147483648; writeln(-n); end.",
        "begin writeln(-2147483648 div -1); end.",
        "begin writeln(9223372036854775807 + 1); end.",
        "begin writeln(-9223372036854775808 - 1); end.",
        "begin writeln(-9223372036854775808 * -1); end.",
        "begin writeln(9223372036854775807 * 2); end.",
        "begin writeln(-9223372036854775808 div -1); end."}) runtime_error(source, "E_OVERFLOW");
    result("begin Writeln(1e308*1e308);end.","Infinity\n");
    runtime_error("begin var n:int64:=-9223372036854775808;var divisor:=-1;writeln(n mod divisor);end.","E_OVERFLOW");
    runtime_error("begin var n:integer:=-MaxInt-1;var divisor:=-1;writeln(n mod divisor);end.","E_OVERFLOW");
    result("begin writeln(-4611686018427387904 * 2); end.", "-9223372036854775808\n");
    result("begin writeln(-2147483648 * 0, ' ', -2 * -3); end.", "0 6\n");
    runtime_error("begin writeln(1 div 0); end.", "E_DIV_ZERO");
    runtime_error("begin writeln(1 mod 0); end.", "E_DIV_ZERO");
    result("begin Writeln(1/0,'|',0.0/0.0);end.","Infinity|NaN\n");
    for(const auto& [expression,negative]:std::initializer_list<std::pair<std::string_view,bool>>{
        {"(-0.0)*1.0",true},{"(-0.0)/1.0",true},{"(-0.0)+(-0.0)",true},{"(-0.0)+0.0",false}}){
        const auto program=abc::compile("var answer:real;begin answer:="+std::string(expression)+";end.");
        const auto value=std::get<double>(abc::execute_scalar_constant(program));
        require(value==0 && std::signbit(value)==negative,"Real arithmetic preserves the source signed-zero bits");
    }
    runtime_error("begin var n: integer; readln(n); end.", "E_INPUT");
    error([] { (void)run("begin var n: integer; readln(n); end.", "2147483648\n"); }, "E_INPUT");
    error([] { (void)run("begin var n: real; readln(n); end.", "NaN\n"); }, "E_INPUT");
    error([] { (void)run("begin var n: real; readln(n); end.", "++2\n"); }, "E_INPUT");
    error([] { (void)run("begin var s: string; readln(s); end.", "\xff\n"); }, "E_INPUT");
    abc::ExecutionOptions options;
    options.instruction_limit = 100;
    error([&] { (void)run("begin while true do begin end; end.", "", options); }, "E_LIMIT");
    options.cancelled = [] { return true; };
    error([&] { (void)run("begin writeln(1); end.", "", options); }, "E_CANCELLED");
    options = {};
    options.output_limit = 2;
    error([&] { (void)run("begin writeln('abc'); end.", "", options); }, "E_LIMIT");
    runtime_error("begin var s:string := 'a'; var n := 0; while n < 30 do begin s := s + s; n := n + 1; end; end.", "E_LIMIT");
}

void standard_library() {
    result("uses PABCSystem; begin writeln(Abs(-7), ' ', Abs(-7.5), ' ', Abs(-9223372036854775807)); end.", "7 7.5 9223372036854775807\n");
    result("begin var n: int64 := Sqr(50000); writeln(n); end.", "2500000000\n");
    result("begin writeln(Sqr(-2147483648), ' ', Sqr(3037000499)); end.", "4611686018427387904 9223372030926249001\n");
    result("begin writeln(Sign(-1), ' ', Sign(0), ' ', Sign(1.5), ' ', Sign(-9223372036854775808)); end.", "-1 0 1 -1\n");
    result("begin writeln(Min(3, -2), ' ', Max(1, 7, 3), ' ', Min(5, 3, 2, 4)); end.", "-2 7 2\n");
    result("begin writeln(Max(9007199254740993, 9007199254740992), ' ', Min(9007199254740993, 9007199254740992, 9007199254740994)); end.", "9007199254740993 9007199254740992\n");
    result("begin writeln(Min(2, 1.5), ' ', Max(1.5, 2, 3.0, 2.5)); end.", "1.5 3\n");
    result("begin writeln(Sqrt(81), ' ', Power(2, -3), ' ', Power(9, 0.5)); end.", "9 0.125 3\n");
    result("begin writeln(ISqrt(0), ' ', ISqrt(1), ' ', ISqrt(2), ' ', ISqrt(15), ' ', ISqrt(16), ' ', ISqrt(MaxInt64)); end.", "0 1 1 3 4 3037000499\n");
    result("begin writeln(Abs(Cbrt(-27) + 3) < 1e-12); end.", "True\n");
    result("begin writeln(Abs(Sin(Pi/2)-1)<1e-12, ' ', Abs(Cos(Pi)+1)<1e-12, ' ', Abs(Tan(Pi/4)-1)<1e-12); end.", "True True True\n");
    result("begin writeln(Sinh(0)=0, ' ', Cosh(0)=1, ' ', Tanh(0)=0); end.", "True True True\n");
    result("begin writeln(Abs(ArcSin(1)-Pi/2)<1e-12, ' ', Abs(ArcCos(-1)-Pi)<1e-12, ' ', Abs(ArcTan(1)-Pi/4)<1e-12); end.", "True True True\n");
    result("begin writeln(Abs(Exp(1)-E)<1e-12, ' ', Abs(Ln(E)-1)<1e-12, ' ', Log(1)=0); end.", "True True True\n");
    result("begin writeln(Abs(Log2(8)-3)<1e-12, ' ', Abs(Log10(100)-2)<1e-12, ' ', Abs(LogN(2,8)-3)<1e-12); end.", "True True True\n");
    result("begin writeln(Abs(DegToRad(180)-Pi)<1e-12, ' ', Abs(RadToDeg(Pi)-180)<1e-12); end.", "True True\n");
    result("begin writeln(Round(0.5), ' ', Round(1.5), ' ', Round(2.5), ' ', Round(-0.5), ' ', Round(-1.5), ' ', Round(-2.5)); end.", "0 2 2 0 -2 -2\n");
    result("begin writeln(Round(1.25,1), ' ', Round(1.35,1), ' ', Round(-1.25,1)); end.", "1.2 1.4 -1.2\n");
    result("begin writeln(Round(2147483647.4), ' ', Round(-2147483648.5)); end.", "2147483647 -2147483648\n");
    result("begin var n: integer := Trunc(-2.8); writeln(n, ' ', Floor(-2.8), ' ', Ceil(-2.8)); end.", "-2 -3 -2\n");
    result("begin writeln(Int(-2.75), ' ', Frac(-2.75), ' ', Trunc(-2147483648.9)); end.", "-2 -0.75 -2147483648\n");
    result("begin writeln(MaxInt, ' ', MaxInt64, ' ', MaxReal=MaxDouble, ' ', MinReal=MinDouble, ' ', MinReal>0); end.", "2147483647 9223372036854775807 True True True\n");
    result("begin writeln(Length(''), ' ', Length('Привет'), ' ', Length('🌍')); end.", "0 6 2\n");
    result("begin writeln(Copy('abcdef', 0, 3), ' ', Copy('abcdef', 4, 2147483647)); end.", "abc def\n");
    result("begin writeln(Copy('abc', 4, 1) = '', ' ', Copy('abc', 1, 0) = '', ' ', Copy('abc', 1, -1) = ''); end.", "True True True\n");
    result("begin writeln(Copy('Привет', 2, 3), ' ', Copy('🌍', 1, 2)); end.", "рив 🌍\n");
    result("begin writeln(Copy('🌍', 1, 1), ' ', Copy('🌍', 2, 1)); end.", "� �\n");
    result("begin writeln(Concat(Copy('🌍', 1, 1), Copy('🌍', 2, 1))); end.", "🌍\n");
    result("begin writeln(Pos('abc','abcabc'), ' ', PosEx('abc','abcabc',2), ' ', LastPos('abc','abcabc'), ' ', LastPos('abc','abcabc',5)); end.", "1 4 4 1\n");
    result("begin writeln(Pos('','abc'), ' ', Pos('x','abc'), ' ', Pos('a','abc',4), ' ', LastPos('aa','aaaa')); end.", "0 0 0 3\n");
    result("begin writeln(Pos('🌍','а🌍б'), ' ', Pos('б','а🌍б'), ' ', LastPos('abc','abcabc',2)); end.", "2 4 0\n");
    result("begin writeln(LastPos('a',''), ' ', LastPos('a','',0)); end.", "0 0\n");
    result("begin writeln(Concat('Привет, ', 'мир')); end.", "Привет, мир\n");
    result("begin var i := 10; Inc(i); Dec(i, 3); Inc(i, -2); writeln(i); end.", "6\n");
    result("begin var i: int64 := 2147483647; Inc(i); Dec(i, -1); writeln(i); end.", "2147483649\n");
    result("begin var i := 10; Inc(i, i); writeln(i); end.", "20\n");
    result("begin var Pi := 7; writeln(Pi); begin var Pi := 2; writeln(Pi); end; end.", "7\n2\n");
    compile_error("begin var n: integer := Sqr(5); end.", "E_TYPE");
    compile_error("begin writeln(Sqrt('bad')); end.", "E_TYPE");
    compile_error("begin writeln(Length(2)); end.", "E_TYPE");
    compile_error("begin writeln(Abs()); end.", "E_TYPE");
    compile_error("begin writeln(Abs(1,2)); end.", "E_TYPE");
    compile_error("begin writeln(Min(true,false)); end.", "E_TYPE");
    compile_error("begin var n := 2.0; Inc(n); end.", "E_TYPE");
    compile_error("begin var n := 2; Inc(n,1.5); end.", "E_TYPE");
    compile_error("begin var n := 2; Inc(n,2147483648); end.", "E_RANGE");
    compile_error("begin var Abs := 2; writeln(Abs(1)); end.", "E_TYPE");
    compile_error("begin writeln('must not run'); if false then writeln(UnknownFunction(1)); end.", "E_NAME");
    compile_error("uses GraphABCHelper; begin end.", "E_UNSUPPORTED");
    std::string nested = "begin writeln(";
    for (int i = 0; i < 140; ++i) nested += "Abs(";
    nested += "1" + std::string(140, ')') + "); end.";
    compile_error(nested, "E_LIMIT");
    for (const auto& source : {"begin writeln(Abs(-2147483648)); end.",
        "begin writeln(Abs(-9223372036854775808)); end.", "begin writeln(Sqr(3037000500)); end.",
        "begin writeln(Round(2147483647.5)); end.", "begin writeln(Trunc(2147483648.0)); end.",
        "begin writeln(Floor(-2147483648.1)); end.", "begin writeln(Ceil(2147483647.1)); end.",
        "begin var i := MaxInt; Inc(i); end.", "begin var i := -2147483648; Dec(i); end.",
        "begin var i := MaxInt64; Inc(i); end."}) runtime_error(source, "E_OVERFLOW");
    for (const auto& source : {"begin writeln(Log2(-1)); end.", "begin writeln(Log10(0)); end.", "begin writeln(ISqrt(-1)); end.",
        "begin writeln(LogN(1, 2)); end.", "begin writeln(LogN(2, 0)); end.",
        "begin writeln(ArcSin(2)); end.", "begin writeln(ArcCos(-2)); end.",
        "begin writeln(Power(-2, 0.5)); end."}) runtime_error(source, "E_DOMAIN");
    require(run("begin Writeln(Sqrt(-1),'|',Ln(0),'|',Exp(1000),'|',Abs(real.NaN),'|',Abs(real.NegativeInfinity));end.")=="NaN|-Infinity|Infinity|NaN|Infinity\n","Elementary real functions preserve original IEEE results");
    runtime_error("begin writeln(Round(1.2,16)); end.", "E_RANGE");
    runtime_error("begin writeln(Round(1.2,-1)); end.", "E_RANGE");
    runtime_error("begin writeln(Pos('a','abc',0)); end.", "E_RANGE");
    runtime_error("begin writeln(LastPos('a','abc',0)); end.", "E_RANGE");
    runtime_error("begin var s:string := 'a'; var n := 0; while n < 21 do begin s := Concat(s,s); Inc(n); end; end.", "E_LIMIT");
    try { (void)run("begin\n  Writeln(ISqrt(-1));\nend."); require(false, "Expected domain error"); }
    catch (const abc::Error& caught) {
        require(caught.location.line == 2 && caught.russian == "Аргумент находится вне области определения функции",
            "Standard library failures retain source location and Russian message");
    }
}

void text_library() {
    result("begin writeln('[',Trim('  abc  '),'] [',TrimLeft('  abc  '),'] [',TrimRight('  abc  '),']'); end.", "[abc] [abc  ] [  abc]\n");
    result("begin writeln(Length(Trim('   ')), ' ', Length(Trim(' ')), ' ', Length(Trim('\t'))); end.", "0 1 1\n");
    result("begin writeln(LeftStr('Привет',3), ' ', RightStr('Привет',3)); end.", "При вет\n");
    result("begin writeln(LeftStr('abc',-1)='', ' ', RightStr('abc',0)='', ' ', LeftStr('abc',100)='abc'); end.", "True True True\n");
    result("begin writeln(ReverseString('abcdef'), ' ', ReverseString('abcdef',2,3)); end.", "fedcba adcbef\n");
    result("begin writeln(ReverseString('',1,0)='', ' ', ReverseString('abc',4,0)='abc'); end.", "True True\n");
    result("begin var s := 'abc'; writeln(ReverseString(s), ' ', s); end.", "cba abc\n");
    result("begin writeln(ReverseString(ReverseString('🌍'))); end.", "🌍\n");
    result("begin writeln(ReverseString('🌍')); end.", "��\n");
    result("begin writeln(CompareStr('abc','abd')<0, ' ', CompareStr('abc','abc')=0, ' ', CompareStr('abcd','abc')>0); end.", "True True True\n");
    result("begin writeln(CompareStr('Я','я')<0, ' ', CompareStr('','')=0, ' ', CompareStr('','a')<0); end.", "True True True\n");
    result("begin writeln(IntToStr(-2147483648),' ',IntToStr(-9223372036854775808),' ',IntToStr(0)); end.", "-2147483648 -9223372036854775808 0\n");
    result("begin var n: integer := StrToInt(' +2147483647 '); writeln(n,' ',StrToInt('-2147483648')); end.", "2147483647 -2147483648\n");
    result("begin writeln(StrToInt(' 42 '),' ',StrToInt('　-42　'),' ',StrToInt('\t42\t')); end.", "42 -42 42\n");
    result("begin writeln(StrToInt64(' +9223372036854775807 '),' ',StrToInt64('-9223372036854775808')); end.", "9223372036854775807 -9223372036854775808\n");
    result("begin writeln(StrToInt('00000000000000000000000042'),' ',StrToInt64('-0')); end.", "42 0\n");
    result("begin writeln(StrToReal('1,234.5','.'),' ',StrToFloat(' +1.25e2 ')); end.", "1234.5 125\n");
    result("begin writeln(StrToReal('1,25',','),' ',StrToFloat('1::25','::')); end.", "1.25 1.25\n");
    result("begin writeln(StrToReal('.5'),' ',StrToReal('5.'),' ',StrToReal('1e-999'),' ',StrToReal('3e-324')>0); end.", "0.5 5 0 True\n");
    result("begin writeln(StrToReal('0e999999999')=0,' ',StrToReal('-1e-999')=0); end.", "True True\n");
    result("begin writeln(FloatToStr(1.25),' ',FloatToStr(-0.5),' ',FloatToStr(1000000.0)); end.", "1.25 -0.5 1000000\n");
    result("begin writeln(FloatToStr(0.0001),' ',FloatToStr(0.00001),' ',FloatToStr(1e16),' ',FloatToStr(1e17)); end.", "0.0001 1E-05 1E+16 1E+17\n");
    result("begin writeln(FloatToStr(-0.0),' ',FloatToStr(1.2345678901234567)); end.", "0 1.23456789012346\n");
    result("begin writeln(StrToInt(IntToStr(MaxInt))=MaxInt,' ',StrToInt64(IntToStr(MaxInt64))=MaxInt64,' ',StrToReal(FloatToStr(MinReal))=MinReal); end.", "True True True\n");
    result("begin var s: string; Readln(s); Writeln(StrToInt64(s)); end.", "42\n", std::string("42 \0\0\n", 6));
    result("begin var s: string; Readln(s); Writeln(StrToReal(s)); end.", "1.5\n", std::string("1.5 \0\n", 6));
    error([] { (void)run("begin var s: string; Readln(s); Writeln(StrToInt64(s)); end.", std::string("42\0 \n", 5)); }, "E_FORMAT");
    error([] { (void)run("begin var s: string; Readln(s); Writeln(StrToInt(s)); end.", std::string("42\0\n", 4)); }, "E_FORMAT");
    runtime_error("begin writeln(StrToInt('999999999999999999999x')); end.", "E_OVERFLOW");
    runtime_error("begin writeln(StrToInt64('999999999999999999999x')); end.", "E_FORMAT");
    for (const auto& source : {"begin writeln(StrToInt('')); end.", "begin writeln(StrToInt('+')); end.",
        "begin writeln(StrToInt('--1')); end.", "begin writeln(StrToInt('1 2')); end.",
        "begin writeln(StrToInt('1.0')); end.", "begin writeln(StrToInt64('9223372036854775807x')); end.",
        "begin writeln(StrToReal('1.2.3')); end.", "begin writeln(StrToReal('1e+')); end.",
        "begin writeln(StrToReal('1,,.2.3')); end.", "begin writeln(StrToReal('1,234.5')); end.",
        "begin writeln(StrToInt64(' 42 ')); end."}) runtime_error(source, "E_FORMAT");
    for (const auto& source : {"begin writeln(StrToInt('2147483648')); end.",
        "begin writeln(StrToInt('-2147483649')); end.", "begin writeln(StrToInt64('9223372036854775808')); end.",
        "begin writeln(StrToInt64('-9223372036854775809')); end.", "begin writeln(StrToReal('1e999')); end."}) runtime_error(source, "E_OVERFLOW");
    for (const auto& source : {"begin writeln(ReverseString('abc',0,1)); end.",
        "begin writeln(ReverseString('abc',1,-1)); end.", "begin writeln(ReverseString('abc',3,2)); end.",
        "begin writeln(ReverseString('',2,0)); end.", "begin writeln(StrToReal('1','')); end."}) runtime_error(source, "E_RANGE");
    compile_error("begin writeln(IntToStr(1.5)); end.", "E_TYPE");
    compile_error("begin var n: integer := StrToInt64('1'); end.", "E_TYPE");
    compile_error("begin writeln(Trim(1)); end.", "E_TYPE");
    compile_error("begin writeln(LeftStr('abc',1.5)); end.", "E_TYPE");
    try { (void)run("begin\n  Writeln(StrToInt('bad'));\nend."); require(false, "Expected conversion failure"); }
    catch (const abc::Error& caught) {
        require(caught.location.line == 2 && caught.russian == "Некорректная запись числа для типа integer",
            "String conversion retains its source line and Russian type-specific message");
    }
}

void mutable_strings() {
    result("begin var s := 'ab'; SetLength(s,5); writeln(Length(s),' [',s,']'); end.", "5 [ab   ]\n");
    result("begin var s: string; SetLength(s,3); writeln('[',s,']'); end.", "[   ]\n");
    result("begin var s := 'abc'; SetLength(s,1); writeln(s); SetLength(s,0); writeln(Length(s)); end.", "a\n0\n");
    result("begin var s := 'abc'; var original := s; SetLength(s,1); writeln(original,' ',s); end.", "abc a\n");
    result("begin var s := 'ab'; Insert('X',s,2); writeln(s); end.", "aXb\n");
    result("begin var s := 'ab'; Insert('X',s,-2147483648); Insert('Y',s,2147483647); writeln(s); end.", "XabY\n");
    result("begin var s := ''; Insert('abc',s,1); Insert('',s,2); writeln(s); end.", "abc\n");
    result("begin var s := 'abc'; Insert(s,s,2); writeln(s); end.", "aabcbc\n");
    result("begin var s := 'abc'; var t := s; Insert('x',s,1); writeln(t,' ',s); end.", "abc xabc\n");
    result("begin var s := 'abcdef'; Delete(s,2,3); writeln(s); end.", "aef\n");
    result("begin var s := 'abc'; Delete(s,0,1); Delete(s,-1,2); Delete(s,4,2); Delete(s,1,-1); Delete(s,1,0); writeln(s); end.", "abc\n");
    result("begin var s := 'abc'; Delete(s,2,2147483647); writeln(s); Delete(s,1,2147483647); writeln(Length(s)); end.", "a\n0\n");
    result("begin var s := ''; Delete(s,1,10); writeln(s=''); end.", "True\n");
    result("begin var s := 'Привет'; Insert('!',s,4); Delete(s,2,3); SetLength(s,2); writeln(s); end.", "Пв\n");
    result("begin var s := '🌍'; SetLength(s,1); writeln(Length(s),' ',s); end.", "1 �\n");
    result("begin var s := '🌍'; Insert('x',s,2); writeln(Length(s),' ',s); end.", "3 �x�\n");
    result("begin var s := '🌍'; Delete(s,1,1); writeln(Length(s),' ',s); end.", "1 �\n");
    result("begin var s := 'outer'; begin var s := 'inner'; SetLength(s,2); writeln(s); end; writeln(s); end.", "in\nouter\n");
    result("begin var s:string := 'x'; if true then SetLength(s,3) else Delete(s,1,1); writeln('[',s,']'); end.", "[x  ]\n");
    result("begin var s := ''; var i := 0; while i<3 do begin Insert(IntToStr(i),s,2147483647); Inc(i); end; writeln(s); end.", "012\n");
    result("begin var s := 'abc'; SetLength(s,Length(s)+2); Insert(Copy(s,1,1),s,2); Delete(s,Length(s),1); writeln('[',s,']'); end.", "[aabc ]\n");
    result("begin var s:string := 'x'; SetLength(s,1048576); writeln(Length(s)); Delete(s,1,1048576); writeln(Length(s)); end.", "1048576\n0\n");
    compile_error("begin SetLength('abc',2); end.", "E_TYPE");
    compile_error("begin var s := 'abc'; SetLength(Trim(s),2); end.", "E_TYPE");
    compile_error("begin var n := 1; SetLength(n,2); end.", "E_TYPE");
    compile_error("begin var s := 'abc'; SetLength(s,2.0); end.", "E_TYPE");
    compile_error("begin var s := 'abc'; SetLength(s,2147483648); end.", "E_RANGE");
    compile_error("begin var s := 'abc'; Insert(1,s,2); end.", "E_TYPE");
    compile_error("begin Insert('a','b',1); end.", "E_TYPE");
    compile_error("begin Delete('abc',1,1); end.", "E_TYPE");
    compile_error("begin var s := 'abc'; Delete(s,1,true); end.", "E_TYPE");
    compile_error("begin SetLength(); end.", "E_TYPE");
    compile_error("begin var s := 'abc'; Insert(s,s); end.", "E_TYPE");
    compile_error("begin var SetLength := 3; var s := 'abc'; SetLength(s,2); end.", "E_TYPE");
    compile_error("begin SetLength(missing,2); end.", "E_NAME");
    runtime_error("begin var s := 'abc'; SetLength(s,-1); end.", "E_RANGE");
    runtime_error("begin var s := 'abc'; SetLength(s,1048577); end.", "E_LIMIT");
    runtime_error("begin var s := ''; SetLength(s,1048576); Insert('x',s,1); end.", "E_LIMIT");
    try { (void)run("begin\n  var s := 'abc';\n  SetLength(s,-1);\nend."); require(false, "Expected string length error"); }
    catch (const abc::Error& caught) {
        require(caught.location.line == 3 && caught.russian == "Длина строки не должна быть отрицательной",
            "String mutation failure retains its source location and Russian explanation");
    }
    auto program = abc::compile("begin var s := 'abc'; Insert('x',s,2); end.");
    for (auto& instruction : program.code) if (instruction.op == abc::Op::mutate_string) instruction.type = abc::Type::integer;
    error([&] { abc::verify(program); }, "E_BYTECODE");
}

void short_string_helpers() {
    result(R"(begin
  var missing: string := nil;
  Writeln(ClipShortString('Pascal',3),' ',PABCSystem.ClipShortString('abc',9),' [',ClipShortString(missing,-1),']');
  Writeln(Ord(GetCharInShortString('abc',0,1)),' ',Ord(GetCharInShortString('abc',3,1)),
    ' ',Ord(GetCharInShortString('a',3,4)),' ',Ord(GetCharInShortString(missing,2,4)));
  Writeln(SetCharInShortString('abc',2,4,'X'),' ',SetCharInShortString('a',3,4,'X'),
    ' [',SetCharInShortString(missing,3,4,'X'),']');
  var s: string := 'abc';
  PABCSystem.SetLengthForShortString(s,6,4); Writeln('[',s,']');
  SetLengthForShortString(s,2,4); Writeln('[',s,']');
  InsertInShortString('123',s,2,4); Writeln('[',s,']');
  s:='a'; PABCSystem.InsertInShortString('12345',s,4,4); Writeln('[',s,']');
end.)","Pas abc []\n3 99 0 0\naXc a []\n[abc ]\n[ab]\n[a123]\n[a123]\n");
    result("begin var a:=Arr('ab');SetLengthForShortString(a[0],3,4);InsertInShortString('X',a[0],0,4);Writeln('[',a[0],']');end.","[Xab ]\n");
    result("begin var s:string:=nil;InsertInShortString(nil,s,2,1);assert(s=nil);SetLengthForShortString(s,0,-1);assert(s='');end.","");
    for(const auto source:{"begin Writeln(ClipShortString('ab',-1));end.",
        "begin Writeln(GetCharInShortString('a',3,2));end.",
        "begin Writeln(SetCharInShortString('a',0,3,'x'));end."})runtime_error(source,"E_BOUNDS");
    runtime_error("begin var s:string:='ab';SetLengthForShortString(s,3,1);end.","E_RANGE");
    runtime_error("begin var s:string:=nil;SetLengthForShortString(s,1,3);end.","E_NIL");
    runtime_error("begin var s:string:='a';InsertInShortString(nil,s,1,3);end.","E_NIL");
    compile_error("begin SetLengthForShortString('ab',2,3);end.","E_TYPE");
    auto program=abc::compile("begin var s:='ab';SetLengthForShortString(s,3,3);end.");
    for(auto& op:program.code)if(op.op==abc::Op::mutate_string)op.op=abc::Op::call_builtin;
    error([&]{abc::verify(program);},"E_BYTECODE");
    result(R"(begin
  var s: string := 'old';
  ReadShortString(s,-1); Writeln('[',s,']');
  ReadShortString(s,2); Writeln('[',s,']');
  PABCSystem.ReadShortString(s,9); Writeln('[',s,']');
  ReadShortString(s,3); Writeln('[',s,']');
  Readln;
  ReadShortString(s,2); Writeln('[',s,']');
  ReadShortString(s,3); Writeln(s.Length);
  foreach var ch in s do Write(Ord(ch),' ');
  Writeln;
end.)","[]\n[ab]\n[cdef]\n[]\n[XY]\n3\n65535 65535 65535 \n","abcdef\r\nXY");
    result(R"(begin
  var t:Text;
  var s:string;
  Rewrite(t,'abc-short-string-read.txt');
  Writeln(t,'abcdef'); Writeln(t,'XYZ'); Close(t); Reset(t);
  ReadShortStringFromFile(t,s,2); Writeln('[',s,']');
  PABCSystem.ReadShortStringFromFile(t,s,9); Writeln('[',s,']');
  ReadShortStringFromFile(t,s,3); Writeln('[',s,']');
  Readln(t);
  ReadShortStringFromFile(t,s,0); Writeln('[',s,']');
  ReadShortStringFromFile(t,s,9); Writeln('[',s,']');
  Readln(t);
  ReadShortStringFromFile(t,s,3); Writeln('[',s,']');
  Close(t); Erase(t);
end.)","[ab]\n[cdef]\n[]\n[]\n[XYZ]\n[]\n");
    compile_error("begin var t:Text; ReadShortStringFromFile(t,'abc',2);end.","E_TYPE");
}

void short_string_types() {
    result(R"(const Width = 1+2;
type Small = string[Width];
type Held = record s: Small; end;
type Box = class s: Small; end;
const ClippedConstant: Small = 'abcdef';
var global: Small;
function Clipped(const s: Small): Small := s+'!';
function IsNil(s: string): boolean := s=nil;
procedure Change(var s: Small); begin s:='abcde'; s[2]:='Y'; end;
begin
  var s: Small;
  var r: Held;
  var a:=new Small[1];
  var f:array[1..1] of Small;
  var box:=new Box;
  assert(not IsNil(box.s));
  var normal:=new string[2];
  Writeln('[',s,'][',a[0],'][',r.s,'][',f[1],'][',global,'] ',IsNil(default(Small)),' ',normal[0]=nil);
  Writeln(ClippedConstant,' ',Clipped('abcdef'));
  Change(r.s); a[0]:=r.s+'-'; f[1]:='uvwxyz'; Writeln(a[0],' ',f[1]);
  s:='a'; Writeln(Ord(s[0]),' ',Ord(s[3]));
  s[3]:='z'; SetLength(s,5);
  Insert('bc',s,2); Delete(s,2,1); s+='xyz';
  Writeln('[',s,'] ',Length(s),' ',s.Length);
  Writeln(typeof(Small).Name,' ',s.GetType.Name);
  var big: ShortString := StringOfChar('b',256); Writeln(big.Length);
end.)","[][][][][] True False\nabc abc\naYc uvw\n1 0\n[acx] 3 3\nString String\n255\n");
    result("begin var s:string[2];Read(s);Writeln('[',s,']');Readln(s);Writeln('[',s,']');Readln(s);Writeln('[',s,']');end.",
        "[ab]\n[cd]\n[xy]\n","abcdef\r\nxyz\r\n");
    result(R"(begin
  var t:Text;
  var s:string[2];
  Rewrite(t,'abc-short-type.txt'); Writeln(t,'abcdef'); Writeln(t,'xyz'); Close(t); Reset(t);
  Read(t,s); Writeln('[',s,']'); Readln(t,s); Writeln('[',s,']');
  Readln(t,s); Writeln('[',s,']'); Close(t); Erase(t);
end.)","[ab]\n[cd]\n[xy]\n");
    compile_error("begin var s:string[0];end.","E_RANGE");
    compile_error("begin var s:string[256];end.","E_RANGE");
    compile_error("begin var s:string[4294967297];end.","E_RANGE");
    compile_error("begin var s:string[-4294967295];end.","E_RANGE");
    compile_error("begin var s:string[1.5];end.","E_TYPE");
    compile_error("procedure Change(var s:string[2]); begin end; begin var s:string[3]; Change(s); end.","E_TYPE");
    runtime_error("begin var s:string[2]:='a'; Writeln(s[3]); end.","E_BOUNDS");
    runtime_error("begin var s:string[2]:='a'; s[0]:='x'; end.","E_BOUNDS");
}

void typed_pointers() {
    result(R"(type Tiny=string[3];
type Row=record s:Tiny; unbounded:string; n:integer; end;
type RowPointer=^Row;
procedure Edit(var r:Row);
begin
  r.s:='abcdef';
  r.n:=17;
end;
function IsNil(s:string):boolean := s=nil;
begin
  var p:RowPointer;
  Dispose(p);
  assert(p=nil);
  New(p);
  Writeln(IsNil(p^.s),' ',IsNil(p^.unbounded),' ',p^.n);
  Edit(p^);
  var alias:=p;
  New(p);
  Writeln(IsNil(p^.s),' [',alias^.s,'] ',alias^.n);
  Dispose(p);
  assert(alias<>nil);
  Dispose(alias);
  Writeln(p=nil,' ',alias=nil);
end.)","False False 0\nFalse [abc] 17\nTrue True\n");
    result("begin var p:^^integer; New(p); New(p^); p^^:=42; Writeln(p^^); Dispose(p^); Dispose(p); end.","42\n");
    runtime_error("begin var p:^integer; Writeln(p^); end.","E_NIL");
    try {
        (void)run("begin var p:^integer; New(p); var alias:=p; Dispose(p); Writeln(alias^); end.");
        require(false,"Dereferencing an alias after Dispose must fail");
    } catch (const abc::Error& diagnostic) {
        require(diagnostic.code=="E_NIL" && std::string_view(diagnostic.what())=="Cannot dereference a disposed pointer"
            && diagnostic.russian=="Нельзя разыменовать освобождённый указатель","Disposed pointer diagnostic is bilingual");
    }
    compile_error("begin var x:=1; New(x); end.","E_TYPE");
    compile_error("begin var p:^integer; var q:^real; p:=q; end.","E_TYPE");
    auto invalid=abc::compile("begin var p:^integer; New(p); end.");
    for (auto& instruction:invalid.code)
        if (instruction.op==abc::Op::pointer_call) instruction.type=abc::Type::integer;
    error([&]{abc::verify(invalid);},"E_BYTECODE");
}

void boxed_object_values() {
    result(R"(type AnyScalar=System.Object;
begin
  var values:array of object := (1,byte(2),'three',nil);
  Writeln(integer(values[0]),' ',byte(values[1]),' ',string(values[2]),' ',values[3]=nil);
  Writeln(values[0].GetType.Name,' ',values[1].GetType.Name,' ',values[2].GetType.Name);
  var s:string := nil;
  var value:AnyScalar := s;
  assert(value=nil);
  assert(string(value)=nil);
  value:=AnyScalar(7);
  Writeln(integer(value),' ',typeof(AnyScalar).FullName);
  values:=new object[2](true,3.5);
  Writeln(boolean(values[0]),' ',real(values[1]));
end.)","1 2 three True\nInt32 Byte String\n7 System.Object\nTrue 3.5\n");
    runtime_error("begin var o:object:=byte(2); Writeln(integer(o)); end.","E_CAST");
    runtime_error("begin var o:object:=nil; Writeln(integer(o)); end.","E_NIL");
    compile_error("begin var o:object:=1; var n:integer:=o; end.","E_TYPE");
}

void global_routine_overloads() {
    result(R"(type ActionOnInteger = function(n: integer): integer;
function Pick(n: integer): integer := n+10;
function Pick(s: string): integer := s.Length;
function Pick(n: integer; extra: integer): integer := n*extra;
function WithDefault(s: string; n: integer := 7): integer := s.Length+n;
function WithDefault(n: integer): integer := n;
function Fixed(n: integer): integer := n+10;
function Fixed(params ns: array of integer): integer := ns.Length;
procedure Mutate(var n: integer); begin n+=3; end;
procedure Mutate(s: string); begin Write(s); end;
function Natural: integer := 42;
function Natural(s: string): integer := s.Length;
begin
  var f:ActionOnInteger := Pick;
  var g:=Arr(1,2).Select(f).ToArray;
  assert((Pick(2)=12) and (Pick('abc')=3) and (Pick(3,4)=12));
  assert((f(4)=14) and (g[0]=11) and (g[1]=12));
  assert((WithDefault('ab')=9) and (WithDefault(5)=5));
  assert((Fixed(3)=13) and (Fixed(1,2)=2));
  var x:=1; Mutate(x); Mutate('hi'); assert(x=4);
  assert(Natural=42);
  Writeln(' ',x,' ',f(4),' ',g[1]);
end.)","hi 4 14 12\n");
    result("procedure P(s:set of byte);begin Write(s.Count);end;procedure P(s:string);begin Write(s);end;begin P([1,2]);end.","2");
    compile_error("procedure P(x:integer);begin end;procedure P(y:integer);begin end;begin end.","E_DUPLICATE");
    compile_error("procedure P(x:byte;y:integer);begin end;procedure P(x:integer;y:byte);begin end;begin var b:byte:=1;P(b,b);end.","E_TYPE");
    compile_error("procedure P(x:integer);begin end;procedure P(x:string);begin end;begin P(true);end.","E_TYPE");
    compile_error("procedure P(x:integer);begin end;procedure P(x:string);begin end;begin var p1:=P;end.","E_TYPE");
}

void integral_set_relations() {
    result(R"(type Bytes=set of byte; Ints=set of integer; Wide=set of int64;
function AsBytes:Bytes; begin Write('B');Result:=[1,255];end;
function AsInts:Ints; begin Write('I');Result:=[1];end;
begin
  var b:Bytes:=[1,255];
  var i:Ints:=[1];
  assert(AsInts < AsBytes);
  assert(AsBytes > AsInts);
  assert((i<=b) and (b>=i) and not(b<=i));
  assert(not([257]<b) and not([256]<=b) and not(b>= [-1]));
  assert(b < [1,255,256]);
  var a:=Arr(1,1);
  var twoInts: Ints := [1,2];
  var threeInts: Ints := [1,2,3];
  assert((i<a) and (a>i) and not(a=i));
  assert(a=twoInts);
  assert(twoInts=a);
  assert((a <= twoInts) and not(twoInts<=a));
  assert(a < threeInts);
  b:=[1];
  assert((b=a) and (b<=a) and not(b<a) and not(a>b));
  var w:Wide:=SetOf(int64(300),int64(500));
  assert(([300]<w) and (w>[300]) and not([300]<=w) and not(w>=[300]));
  assert(([255,255]<=SetOf(int64(255))) and (SetOf(int64(255)) >= [255]));
  w:=SetOf(int64(300));
  assert(not(w<[300,500]) and not([300,500]>w) and (w<=[300,500]) and ([300,500]>=w));
  assert(w<=Arr(300,500));
  w:=SetOf(int64(4294967297));
  assert((w<=[1]) and not(w<[1,2]));
end.)","IBBI");
    runtime_error("begin var a:array of integer; var b:set of byte; assert(a<b); end.","E_NIL");
    runtime_error("begin var a:array of integer; assert(a<[1]); end.","E_NIL");
    for (const auto method:{abc::NewSetMethod::integer_less_left,abc::NewSetMethod::integer_array_less_left}) {
        auto program=abc::compile(method==abc::NewSetMethod::integer_less_left
            ? "begin var b:set of byte;assert([1]<b);end."
            : "begin var a:=Arr(1);assert(a<[1]);end.");
        for (auto& op:program.code)
            if(op.op==abc::Op::new_set_call && op.operand==static_cast<std::size_t>(method))op.operand|=128U;
        error([&]{abc::verify(program);},"E_BYTECODE");
    }
}

void subrange_types() {
    result(R"(const LeftEdge = -2;
type Index = LeftEdge..(2+1);
     Alias = Index;
     Letter = 'b'..'d';
     Color = (red,green,blue);
     Cool = green..blue;
     Narrow = byte(1)..byte(3);
     Data = array[Alias,Letter] of integer;
function Larger(value: integer): Narrow; begin exit(value); end;
procedure Take(value: byte); begin Write(value, ' '); end;
begin
  var a: Data;
  var n: 1..3 := 45;
  var letterValue: Letter := 'a';
  var colorValue: Cool := red;
  a[-2,'d'] := 7;
  a[3,'b'] := 9;
  Take(n);
  Write(default(Index), ' ', Larger(260), ' ', letterValue, ' ', colorValue, ' ');
  Writeln(Low(a), ' ', High(a), ' ', a[-2,'d'], ' ', a[3,'b']);
end.)", "45 0 4 a red -2 3 7 9\n");
    result("type R=byte(1)..byte(3);begin var x:integer:=258;var n:=R(x);Writeln(n);end.","2\n");
    result("begin foreach var n:integer in 1..3 do Write(n);end.","123");
    result("type R=-2..3; const LowValue:R=-2; HighValue:1..4=2+2; begin Writeln(LowValue,' ',HighValue);end.","-2 4\n");
    compile_error("type R=1..3; const Outlier:R=4; begin end.","E_RANGE");
    compile_error("const Outlier:-4..-2=-5; begin end.","E_RANGE");
    compile_error("var i:integer;const a:array of set of integer=([i]);begin end.","E_TYPE");
    result(R"(const a:array of set of byte=([1,2],[],[8..10]);
begin
  var b: set of byte := Arr(2,1,2);
  var l: set of longword := [1,2];
  var w: set of uint64 := [1,2];
  var g: set of BigInteger := [-2,3];
  assert((b=a[0]) and (a[1]=[]) and (a[2]=[8..10]));
  assert((b=Arr(1,2,2)) and (Arr(2,1,2)=b));
  assert((b<>[256,2]) and ([-1,2]<>w) and (l<>[-1,2]));
  assert((l=[1,2]) and ([2,1]=w) and (g=[BigInteger(-2),BigInteger(3)]));
end.)","");
    runtime_error("begin var b:set of byte;var a:=[1,256];b:=a;end.","E_RANGE");
    runtime_error("begin var b:set of uint64;var a:=Arr(-1,2);b:=a;end.","E_RANGE");
    result(R"(begin
  var b: set of byte;
  var small: shortint := -1;
  var i: integer := -1;
  var wide: int64 := -1;
  b.Add(small);
  assert((small in b) and b.Contains(i) and (byte.MaxValue in b));
  Exclude(b,i);
  assert(b=[]);
  var numbers := [byte(255),small];
  assert(numbers.Count=1);
  var u := [i,wide,uint64(1)];
  assert(u.Count=3);
  assert(uint64(4294967295) in u);
  assert(uint64.MaxValue in u);
end.)","");
    result("begin var b:=SetOf(byte(255));foreach x:shortint in b do Writeln(x);foreach y:byte in Arr(256,-1) do Writeln(y);end.","-1\n0\n255\n");
    result("begin foreach c:uint64 in Arr(-1) do Writeln(c);foreach d:int64 in Arr(longword.MaxValue) do Writeln(d);end.","4294967295\n-1\n");
    result(R"(type Bytes=set of byte; Ints=set of integer; Wide=set of int64;
function B:Bytes; begin Write('B');Result:=[2,1];end;
function I:Ints; begin Write('I');Result:=[300,1];end;
begin
  var total: Ints := B+I;
  foreach var n in total do Write(' ',n);
  var b:Bytes:=[1,2];
  var w:Wide:=SetOf(int64(5000000000),int64(1));
  var a:=Arr(300,1,1);
  assert((a*b=[1]) and (b-a=[2]) and (a-b=[300]));
  assert((a*w=[1]) and (a-w=[300]) and (w-a=SetOf(int64(5000000000))));
  assert((a+w=SetOf(int64(5000000000),int64(1),int64(300))) and (b=[1,2]));
end.)", "BI 300 1 2");
    compile_error("begin var a:5..1;end.","E_RANGE");
    compile_error("begin var a:1..'c';end.","E_TYPE");
    compile_error("begin var n:=2;var a:n..4;end.","E_TYPE");
    compile_error("type R=int64(1)..int64(4);begin var a:array[R] of integer;end.","E_RANGE");
    result("procedure Take(value: byte);begin Writeln(value);end;begin var n:=45; Take(n);end.","45\n");
}

void case_statements() {
    result(R"(const last=2+3;
type Color=(red,green,blue);
function Ordinal: integer; begin Write('O'); Result:=5; end;
function TextValue: string; begin Write('S'); Result:='cat'; end;
function Wide: int64; begin Write('W'); Result:=9; end;
begin
  case Ordinal of 0..3: Write('bad'); last,7: Write('A'); else Write('bad'); end;
  case TextValue of 'dog','cat': Write('B'); else Write('bad'); end;
  case Wide of 1..2: Write('bad'); 8..10: Write('C'); end;
  case true of false..true: Write('D'); end;
  case green of red..blue: Write('E'); end;
  case TextValue of else Write('F'); end;
  case Ordinal of else Write('G'); end;
  case Wide of else Write('H'); end;
  case 9 of 1: Write('bad'); end;
  case 'a' of 'a': ; else Write('bad'); end;
end.)", "OASSBWWWWCDEFOGWH");
    result(R"(function Pick(x: integer): integer;
begin
  case x of
    1: exit(4);
    2: begin var y:=7; exit(y); end;
    else Result:=3; Result+=5;
  end;
end;
begin
  for var i:=1 to 4 do
    case i of
      1: continue;
      3: break;
      else Write(Pick(i));
    end;
  Write(Pick(1),Pick(9));
end.)", "748");
    result("begin case int64(-1) of int64.MinValue..-1: Write('x'); end; end.","x");
    result("begin case uint64.MaxValue of -1: Write('u'); end; case longword.MaxValue of $FFFFFFFF: Write('l'); end; end.","ul");
    result("type T=(one,two);begin var n:T:=two;case n of one:Write('bad');two:Write('ok');end;end.","ok");
    compile_error("begin case 2 of 0..2:; 2..4:; end; end.","E_DUPLICATE");
    compile_error("begin case 2 of 0..3:; 2:; end; end.","E_DUPLICATE");
    compile_error("begin case 2 of 5..1:; end; end.","E_RANGE");
    compile_error("begin var n:=2;case n of n:;end;end.","E_TYPE");
    compile_error("begin case 1.5 of 1:;end;end.","E_TYPE");
    compile_error("begin var s:string;case s of 'ab'..'cd':;end;end.","E_TYPE");
    compile_error("begin var s:string;case s of 'a','a':;end;end.","E_DUPLICATE");
    compile_error("begin case byte(1) of 256:;end;end.","E_RANGE");
    compile_error("begin case 1 of 1:var a:=7;end;end.","E_SYNTAX");
}

void language_foundations() {
    result("begin var a: array of integer; SetLength(a,3); a[0]:=10; a[2]:=20; writeln(Length(a),' ',a[1],' ',a[0]+a[2]); end.", "3 0 30\n");
    result("begin var a := Arr(1,2,3); var b := a; b[1]:=9; writeln(a[1]); SetLength(b,4); b[1]:=7; writeln(a[1],' ',b[3]); end.", "9\n9 0\n");
    result("begin var a := new real[2]; a[0]:=3; writeln(a.Length,' ',a[0]); end.", "2 3\n");
    result("begin var a := Arr(1,2.5); writeln(a[0]+a[1]); end.", "3.5\n");
    result("type Point = record x,y: integer; end; begin var p: Point; p.x:=4; p.y:=5; var q:=p; q.x:=9; writeln(p.x,' ',q.x,' ',p.y); end.", "4 9 5\n");
    result("type Point = record x: integer; end; begin var a: array of Point; SetLength(a,2); a[0].x:=7; writeln(a[0].x,' ',a[1].x); end.", "7 0\n");
    result("type Inner=record x: integer; end; Outer=record p: Inner; end; begin var a: Outer; a.p.x:=6; var b:=a; b.p.x:=8; writeln(a.p.x,' ',b.p.x); end.", "6 8\n");
    result("function Twice(x: integer): integer; begin Result:=x*2; end; begin writeln(Twice(21)); end.", "42\n");
    result("function F(n: integer): int64; begin if n<=1 then Exit(1); Result:=n*F(n-1); end; begin writeln(F(10)); end.", "3628800\n");
    result("function F(n: integer): integer; begin if n=0 then F:=1 else F:=n*F(n-1); end; begin writeln(F(5)); end.", "120\n");
    result("procedure Add(var n: integer; step: integer); begin n:=n+step; end; begin var n:=10; Add(n,5); writeln(n); end.", "15\n");
    result("procedure Bump(var x,y: integer); begin Inc(x); Inc(y); end; begin var n:=1; Bump(n,n); writeln(n); end.", "3\n");
    result("var g: integer; procedure Bump; begin Inc(g); end; begin Bump; Bump(); writeln(g); end.", "2\n");
    result("function Message: string; begin Result:='Привет'; end; begin writeln(Message); end.", "Привет\n");
    result("procedure Ignore; begin Exit; writeln('bad'); end; begin Ignore; writeln('ok'); end.", "ok\n");
    result("type P=record x: integer; end; procedure Change(p: P); begin p.x:=8; end; begin var p:P; p.x:=3; Change(p); writeln(p.x); end.", "3\n");
    result("type P=record x: integer; end; procedure Change(var p: P); begin p.x:=8; end; begin var p:P; Change(p); writeln(p.x); end.", "8\n");
    result("procedure Change(a: array of integer); begin a[0]:=8; SetLength(a,3); end; begin var a:=Arr(1); Change(a); writeln(a[0],' ',Length(a)); end.", "8 1\n");
    result("procedure Change(var a: array of integer); begin SetLength(a,3); end; begin var a:=Arr(1); Change(a); writeln(Length(a)); end.", "3\n");
    result("procedure Change(var n: integer); begin n:=9; end; begin var a:=Arr(1,2); Change(a[1]); writeln(a[1]); end.", "9\n");
    result("begin var xs := new List<integer>; xs.Add(3); xs.Add(5); xs[0]:=2; writeln(xs.Count,' ',xs.Contains(5)); xs.RemoveAt(0); writeln(xs[0]); xs.Clear(); writeln(xs.Count); end.", "2 True\n5\n0\n");
    compile_error("function F(x: integer): integer; begin Result:='bad'; end; begin end.", "E_TYPE");
    compile_error("procedure P(var x: integer); begin end; begin P(1); end.", "E_TYPE");
    compile_error("procedure P(var x: int64); begin end; begin var n:=1; P(n); end.", "E_TYPE");
    compile_error("begin var a:=Arr(1,2); a[0]:='bad'; end.", "E_TYPE");
    compile_error("type P=record x: integer; end; begin var p:P; p.missing:=1; end.", "E_NAME");
    compile_error("type P=record x: integer; end; Q=record x: integer; end; begin var p:P; var q:Q; p:=q; end.", "E_TYPE");
    runtime_error("begin var a:=Arr(1); writeln(a[-1]); end.", "E_BOUNDS");
    runtime_error("begin var a:=new integer[-1]; end.", "E_RANGE");
    runtime_error("procedure &Loop; begin &Loop; end; begin &Loop; end.", "E_LIMIT");
}

void aggregate_semantics() {
    result("begin writeln('nil'); var a:=Arr('nil','value'); writeln(a[0]); end.", "nil\nnil\n");
    result("begin var a: array of integer; writeln(a=nil,' ',Length(a)); SetLength(a,0); writeln(a=nil,' ',High(a)); end.", "True 0\nFalse -1\n");
    result("begin var a:=Arr(3,1,2); var b:=Copy(a); Sort(a); SortDescending(b); writeln(a[0],a[1],a[2],' ',b[0],b[1],b[2]); FillByValue(a,9); writeln(a[2]); end.", "123 321\n9\n");
    result("type P=record x: integer; end; begin var a:=new P[2]; a[0].x:=3; var b:=Copy(a); b[0].x:=8; writeln(a[0].x,' ',b[0].x); end.", "3 8\n");
    result("type P=record x: integer; end; procedure Replace(var p:P; var x:integer); var q:P; begin q.x:=7; p:=q; x:=9; end; begin var p:P; Replace(p,p.x); writeln(p.x); end.", "9\n");
    result("type P=record x: integer; end; begin var p:P; p.x:=3; var xs:=new List<P>; xs.Add(p); p.x:=8; var q:=xs[0]; writeln(q.x,' ',xs.Contains(q),' ',xs.Contains(p)); end.", "3 True False\n");
    result("var calls:integer; function Index:integer; begin Inc(calls); Result:=0; end; begin var a:=Arr('abc'); SetLength(a[Index()],5); writeln(calls,' [',a[0],']'); end.", "1 [abc  ]\n");
    result("begin var a:=Arr(1,2); Inc(a[0],2); Dec(a[1]); Readln(a[1]); writeln(a[0],' ',a[1]); end.", "3 7\n", "7\n");
    result("function Step(var x:integer):integer; begin x:=10; Result:=2; end; begin var x:=1; Inc(x,Step(x)); writeln(x); end.", "12\n");
    result("var text:string; function Position:integer; begin text:='XYZ'; Result:=2; end; begin text:='abc'; Insert('!',text,Position()); writeln(text); end.", "X!YZ\n");
    result("begin var a:array of array of integer; SetLength(a,2); SetLength(a[0],3); a[0][1]:=7; writeln(a[0][1],' ',Length(a[1])); end.", "7 0\n");
    result("type R=record a,b:record x:integer; end; end; begin var r:R; r.a.x:=3; r.b:=r.a; writeln(r.b.x); end.", "3\n");
    runtime_error("begin var a: array of integer; writeln(a[0]); end.", "E_NIL");
    runtime_error("begin var xs:List<integer>; writeln(xs.Count); end.", "E_NIL");
    runtime_error("begin var a:=Arr(1); writeln(a[1]); end.", "E_BOUNDS");
    runtime_error("begin var a:=new integer[1048577]; end.", "E_LIMIT");
    compile_error("begin var a:=nil; end.", "E_TYPE");
    result("begin writeln(nil); end.", "nil\n");
    compile_error("procedure P; begin end; begin var x:=P(); end.", "E_TYPE");
    compile_error("procedure P; begin Exit(1); end; begin end.", "E_TYPE");
    auto program=abc::compile("procedure P(var x:integer); begin x:=2; end; begin var x:=1; P(x); end.");
    program.routines[0].parameters[0].type=abc::Type::string;
    error([&] { abc::verify(program); }, "E_BYTECODE");
    program=abc::compile("type R=record x:integer; end; begin var r:R; end.");
    program.types[0].fields[0].type=static_cast<abc::Type>(64);
    error([&] { abc::verify(program); }, "E_BYTECODE");
}

void ini_files() {
    namespace fs=std::filesystem;
    const auto root=fs::temp_directory_path();
    const auto directory=root/fs::path("ABC native ini "+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if(!fs::create_directory(directory))throw std::runtime_error("Cannot create IniFile test directory");
    struct Cleanup {fs::path path,root;~Cleanup(){std::error_code e;const auto parent=fs::weakly_canonical(root,e),target=fs::weakly_canonical(path,e);if(!e && target.parent_path()==parent && target.filename().generic_u8string().starts_with(u8"ABC native ini "))fs::remove_all(target,e);}} cleanup{directory,root};
    auto quote=[](const fs::path& p){std::string result="'";for(auto c:p.generic_u8string()){result+=static_cast<char>(c);if(c==u8'\'')result+='\'';}return result+"'";};
    const auto path=directory/fs::path(u8"Настройки.ini"),other=directory/"other.ini";const auto file=quote(path),second=quote(other),folder=quote(directory);
    const std::string nl=
#ifdef _WIN32
        "\r\n";
#else
        "\n";
#endif
    result("uses IniFile;begin var f:=new TIniFile("+file+");Writeln(FileExists("+file+"),' ',f.FileName="+file+");Writeln(f.ReadString('s','k','fallback'),' ',f.ReadInteger('s','n',42),' ',f.ReadBoolean('s','b',True));f.WriteString('s','k','hello');f.WriteInteger('s','n',-123);f.WriteBoolean('s','b',True);Writeln(f.ReadString('s','k','?'),' ',f.ReadInteger('s','n',0),' ',f.ReadBoolean('s','b',False));f.Save;end.","True True\nfallback 42 True\nhello -123 True\n");
    require(abc::to_utf8(abc::read_text_file(abc::FileContext{},path.u16string(),{}))=="[s]"+nl+"b=True"+nl+"k=hello"+nl+"n=-123"+nl+nl,"IniFile Save preserves sorted entries and blank section separator");
    result("uses IniFile;type Config=IniFile.TIniFile;begin var f:=Config.Create("+file+");var alias1:=f;alias1.WriteInteger('s','n',7);Writeln(f=alias1,' ',f.ReadInteger('s','n',0),' ',default(Config)=nil);var a:=new Config[2];Writeln(a[0]=nil);a[0]:=f;var g:=new IniFile.TIniFile("+file+");Writeln(f<>g,' ',g.ReadInteger('s','n',0),' ',a[0]=f);end.","True 7 True\nTrue\nTrue -123 True\n");
    result("uses IniFile;type R=record config:TIniFile;end;procedure Put(var f:TIniFile);begin f.WriteString('s','k','shared');end;function Make(name:string):TIniFile:=new TIniFile(name);begin var r:R;r.config:=Make("+file+");var copy1:=r;Put(copy1.config);Writeln(r.config.ReadString('s','k','?'),' ',r.config=copy1.config);var values:=Lst(r.config);Writeln(values[0]=r.config);end.","shared True\nTrue\n");
    result("uses IniFile;begin var f:=new TIniFile("+file+");f.WriteString('s','bad','not a number');f.WriteString('s','large','2147483648');f.WriteString('s','min','-2147483648');f.WriteString('s','white',#160'+42'#8192);Writeln(f.ReadInteger('s','bad',99),' ',f.ReadInteger('s','large',99),' ',f.ReadInteger('s','min',0),' ',f.ReadInteger('s','white',0));f.WriteString('s','b','TrUe');Writeln(f.ReadBoolean('s','b',False));f.WriteString('s','b',' True');Writeln(f.ReadBoolean('s','b',True));f.WriteString('s','b','True ');Writeln(f.ReadBoolean('s','b',True));f.WriteString('s','b','yes');Writeln(f.ReadBoolean('s','b',True));end.","0 0 -2147483648 42\nTrue\nFalse\nFalse\nFalse\n");
    result("uses IniFile;begin var f:=new TIniFile("+file+");Writeln(f.ReadString('missing',nil,nil)=nil);f.WriteString('s','null',nil);Writeln(f.ReadString('s','null','fallback')=nil);f.Save;var g:=new TIniFile("+file+");Writeln(g.ReadString('s','null',nil)=nil,' ',g.ReadString('s','null','fallback')='');end.","True\nTrue\nFalse True\n");
    for(const auto& expression:{"f.ReadInteger('s','nil',99)","f.ReadBoolean('s','nil',True)"})runtime_error("uses IniFile;begin var f:=new TIniFile("+file+");f.WriteString('s','nil',nil);"+std::string(expression)+";end.","E_NIL");
    for(const auto& expression:{"f.WriteString(nil,'k','v')","f.WriteString('s',nil,'v')","f.ReadString(nil,'k','fallback')","f.ReadString('s',nil,'fallback')"})runtime_error("uses IniFile;begin var f:=new TIniFile("+file+");f.WriteString('s','k','v');"+std::string(expression)+";end.","E_NIL");
    {std::ofstream out(path,std::ios::binary);out<<"\xef\xbb\xbf"<<"outside=ignored\n  [main]  \n key = value  \n=empty-key\n;comment=literal\n[main]\nanswer=first\nanswer=second\n[openX\nx=malformed-header\n[]\nignored=x\n\t[tabs]\nlast=still-empty\n";}
    result("uses IniFile;begin var f:=new TIniFile("+file+");Writeln('[',f.ReadString('main','key ','?'),'] ',f.ReadString('main','','?'),' ',f.ReadString('main',';comment','?'),' ',f.ReadString('main','answer','?'));Writeln(f.ReadString('open','x','?'),' ',f.ReadString('','ignored','fallback'),' ',f.ReadString('tabs','last','fallback'));end.","[ value] empty-key literal second\nmalformed-header fallback fallback\n");
    result("uses IniFile;begin DefaultEncoding:=Encoding.UTF8;var f:=new TIniFile("+second+");f.WriteString('main','é','first');f.WriteString('main','e'#769,'second');f.WriteString('main','z','z');f.WriteString('main','a','a');f.WriteString('main','A','A');f.WriteString('main','','empty');f.WriteString('main','nil-value',nil);Writeln(f.ReadString('main','é','?'),' ',f.ReadString('main','e'#769,'?'),' ',f.ReadString('main','nil-value','?')=nil);f.Save;end.","second second True\n");
    require(abc::to_utf8(abc::read_text_file(abc::FileContext{},other.u16string(),{}))=="[main]"+nl+"=empty"+nl+"a=a"+nl+"A=A"+nl+"é=second"+nl+"nil-value="+nl+"z=z"+nl+nl,"IniFile order, canonical-key equality and original key spelling match independent SortedList golden");
    for(const auto code:{1251,65001,1200,1201,12000,12001}) {
        const auto text=code==1251 ? "Я" : "Я🌍";
        result("uses IniFile;begin DefaultEncoding:=Encoding.GetEncoding("+std::to_string(code)+");var f:=new TIniFile("+file+");f.WriteString('русский','ключ','"+text+"');f.Save;DefaultEncoding:=Encoding.ASCII;var g:=new TIniFile("+file+");Writeln(g.ReadString('русский','ключ','missing'));end.",code==1251 ? "missing\n" : std::string(text)+"\n");
    }
    result("uses IniFile;begin ChDir("+folder+");var f:=new TIniFile('relative.ini');f.WriteString('s','k','value');MkDir('sub');ChDir('sub');f.Save;Writeln(f.FileName,' ',ReadAllLines('relative.ini'));end.","relative.ini [[s],k=value,]\n");
    runtime_error("uses IniFile;begin var f:=new TIniFile("+quote(directory/"missing"/"bad.ini")+");end.","E_IO");
    runtime_error("uses IniFile;begin var f:=new TIniFile('');end.","E_IO");
    runtime_error("uses IniFile;begin var f:TIniFile;f.Save;end.","E_NIL");
#ifdef _WIN32
    runtime_error("uses IniFile;begin var writer:=OpenWrite("+file+");writer.Write('[s]');writer.Flush;var f:=new TIniFile("+file+");end.","E_IO");
    runtime_error("uses IniFile;begin var f:=new TIniFile("+file+");var reader:=OpenRead("+file+");f.Save;end.","E_IO");
#endif
    {
        const auto program=abc::compile("uses IniFile;function Arg:string;begin Write('ARG');Result:='s';end;begin var f:TIniFile;\nf.ReadString(Arg,Arg,Arg);end.");std::istringstream in;std::ostringstream out;
        try{abc::execute(program,in,out);require(false,"Expected nil IniFile");}catch(const abc::Error& e){require(e.code=="E_NIL" && e.location.line==2 && !e.russian.empty(),"IniFile nil error preserves source and both languages");}require(out.str()=="ARGARGARG","IniFile arguments execute before nil receiver failure");
    }
    result("uses IniFile;type Pair=(TIniFile,integer);begin var f:TIniFile;var pair:Pair:=(f,7);Writeln(pair.Item1=nil,' ',pair.Item2);end.","True 7\n");
    result("uses IniFile;type Box=class public config:TIniFile:=new TIniFile("+file+");end;begin var box:=new Box;box.config.WriteInteger('s','n',42);Writeln(box.config.ReadInteger('s','n',0));end.","42\n");
    result("uses IniFile;begin var f:=new TIniFile("+file+");f.WriteString('','ephemeral','memory');Writeln(f.ReadString('','ephemeral','fallback'));f.Save;var g:=new TIniFile("+file+");Writeln(g.ReadString('','ephemeral','fallback'));end.","memory\nfallback\n");
    compile_error("begin var f:TIniFile;end.","E_UNSUPPORTED");
    for(const auto& statement:{"var f:=new TIniFile","var f:=new TIniFile(1)","var f:TIniFile;f.FileName()","var f:TIniFile;f.FileName:='x'","var f:TIniFile;f.ReadString('s','k')","var f:TIniFile;f.WriteInteger('s','k','bad')","var f:TIniFile;var n:integer:=f.Save"})compile_error("uses IniFile;begin "+std::string(statement)+";end.","E_TYPE");
    for(const auto& member:{"fname","sl","IndexOfSection('s')","IndexOfIdent(0,'k')"})compile_error("uses IniFile;begin var f:TIniFile;Writeln(f."+std::string(member)+");end.","E_ACCESS");
    result("uses IniFile;type TIniFile=class public x:integer;end;begin var f:=new TIniFile;f.x:=7;var other:IniFile.TIniFile:=new IniFile.TIniFile("+file+");Writeln(f.x,' ',other.FileName="+file+");end.","7 True\n");
    {
        const auto p=abc::compile("uses IniFile;begin var f:TIniFile;Writeln(f.FileName);end.");
        for(unsigned mode=0;mode<8;++mode){auto bad=p;
            if(mode==0)bad.types[0].name="bad";
            if(mode==1)bad.types[0].element=abc::Type::string;
            if(mode==2)bad.types[0].key=abc::Type::integer;
            if(mode==3)bad.types[0].fields.push_back({"field",abc::Type::integer});
            if(mode==4)bad.types[0].rank=2;
            if(mode==5)for(auto& op:bad.code)if(op.op==abc::Op::ini_call)op.operand=999;
            if(mode==6)for(auto& op:bad.code)if(op.op==abc::Op::ini_call)op.type=abc::Type::integer;
            if(mode==7)for(auto& op:bad.code)if(op.op==abc::Op::make_default)op.operand=1;
            error([&]{abc::verify(bad);},"E_BYTECODE");
        }
    }
    {
        abc::ExecutionOptions options;options.allocation_limit=20;
        error([&]{(void)run("uses IniFile;begin var f:=new TIniFile("+quote(directory/"budget.ini")+");end.","",options);},"E_LIMIT");
        require(!fs::exists(directory/"budget.ini"),"IniFile checks constructor storage budget before creating a file");
        {std::ofstream out(path);for(int i=100;i>0;--i)out<<'['<<i<<"]\nk=v\n";}
        options.allocation_limit=100000;options.instruction_limit=1000;
        error([&]{(void)run("uses IniFile;begin var f:=new TIniFile("+file+");end.","",options);},"E_LIMIT");
        std::error_code ec;fs::rename(path,directory/"released.ini",ec);require(!ec,"IniFile closes its reader after a native resource guard");
    }
}

void file_library() {
    namespace fs=std::filesystem;
    const auto folder=fs::temp_directory_path()/fs::path(std::u8string(u8"ABC native файлы ")+std::u8string{});
    const auto directory=fs::path(folder.native()+fs::path(std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())).native());
    if (!fs::create_directory(directory)) throw std::runtime_error("Cannot create unique file-test directory");
    struct Cleanup {
        fs::path path;
        fs::path root=fs::temp_directory_path();
        ~Cleanup() {
            std::error_code error;
            const auto parent=fs::weakly_canonical(root,error);
            if (error) return;
            const auto target=fs::weakly_canonical(path,error);
            if (!error && target.parent_path()==parent && target.filename().generic_u8string().starts_with(u8"ABC native "))
                fs::remove_all(target,error);
        }
    } cleanup{directory};
    auto quote=[](const fs::path& path) {
        const auto u8=path.generic_u8string(); std::string result="'";
        for (auto c:u8) { result+=static_cast<char>(c); if (c==u8'\'') result+='\''; }
        return result+"'";
    };
    const auto path=directory/fs::path(u8"Текст.txt"), lines=directory/"lines.txt";
    const auto file=quote(path), linefile=quote(lines);
    const std::string native_newline=
#ifdef _WIN32
        "\r\n";
#else
        "\n";
#endif
    for(const auto code:{1251,65001,1200,1201,12000,12001,20127}) {
        const auto e="Encoding.GetEncoding("+std::to_string(code)+")";
        const auto sample=code==1251 ? "Я??" : code==20127 ? "???" : "Я🌍";
        result("begin PABCSystem.WriteAllLines("+file+",Arr('Я🌍','','tail'),"+e+");var a:=PABCSystem.ReadAllLines("+file+","+e+");Writeln(a.Length,' ',a);end.","3 ["+std::string(sample)+",,tail]\n");
        result("begin WriteLines("+file+",Seq('Я🌍','','tail'),"+e+");Writeln(ReadAllLines("+file+","+e+"));end.","["+std::string(sample)+",,tail]\n");
        result("begin WriteAllLines("+file+",Arr('Я🌍','','tail'),"+e+");var s:sequence of string:=ReadLines("+file+","+e+");Writeln(s.ToArray);end.","["+std::string(sample)+",,tail]\n");
    }
    result("begin var a:=new string[3];a[0]:=nil;a[1]:='';a[2]:='tail';WriteAllLines("+file+",a,Encoding.Unicode);Writeln(ReadAllLines("+file+"));end.","[,,tail]\n");
    result("begin WriteAllLines("+file+",new string[0],Encoding.UTF8);Writeln(ReadAllLines("+file+").Length);end.","0\n");
    {std::ifstream in(path,std::ios::binary);const std::string bytes((std::istreambuf_iterator<char>(in)),{});require(bytes=="\xef\xbb\xbf","Empty WriteAllLines emits the selected preamble");}
    result("begin WriteLines("+file+",Arr('one','two'));Writeln(ReadAllLines("+file+"));WriteLines("+file+",Lst('aa','bb'),Encoding.UTF8);Writeln(ReadAllLines("+file+"));end.","[one,two]\n[aa,bb]\n");
    result("function Item(n:integer):string;begin DefaultEncoding:=Encoding.ASCII;Result:='Я🌍';end;begin DefaultEncoding:=Encoding.Unicode;WriteLines("+file+",Range(1,2).Select(Item));Writeln(DefaultEncoding.CodePage,' ',ReadAllLines("+file+"));end.","20127 [Я🌍,Я🌍]\n");
    result("function ReadAllLines(s:string):integer:=7;begin PABCSystem.WriteAllLines("+file+",Arr('one'));Writeln(ReadAllLines('x'),' ',PABCSystem.ReadAllLines("+file+")[0]);end.","7 one\n");
    {std::ofstream out(path,std::ios::binary);out << "a\r\nb\rc\n\nlast";}
    result("begin Writeln(ReadAllLines("+file+",Encoding.ASCII));end.","[a,b,c,,last]\n");
    result("begin WriteLines("+file+",Seq(StringOfChar('a',1023)+'🌍'),Encoding.UTF8);end.","");
    {std::ifstream in(path,std::ios::binary);const std::string bytes((std::istreambuf_iterator<char>(in)),{});require(bytes=="\xef\xbb\xbf"+std::string(1023,'a')+"🌍"+native_newline,"Streaming UTF8 output retains a surrogate pair crossing the writer buffer boundary");}
    {
        abc::ExecutionOptions limited;limited.instruction_limit=150;std::istringstream in;std::ostringstream out;
        error([&]{abc::execute(abc::compile("begin WriteLines("+file+",SeqFill(1000,'line'));end."),in,out,limited);},"E_LIMIT");
    }
    result("begin WriteAllText("+file+",'old');end.","");
    runtime_error("function Item(n:integer):string;begin if n=2 then n:=1 div 0;Result:='first';end;begin WriteLines("+file+",Range(1,2).Select(Item),Encoding.UTF8);end.","E_DIV_ZERO");
    result("begin Write(ReadAllText("+file+"));end.","first"+native_newline);
    result("begin WriteAllText("+file+",'preserve');end.","");
    for(const auto& operation:{"WriteAllLines("+file+",nil,Encoding.UTF8)","WriteAllLines("+file+",Arr('xx'),nil)","WriteLines("+file+",nil,Encoding.UTF8)"})runtime_error("begin "+operation+";end.","E_NIL");
    result("begin Writeln(ReadAllText("+file+"));end.","preserve\n");
    runtime_error("begin WriteAllLines(nil,nil,nil);end.","E_IO");
    runtime_error("begin ReadAllLines(nil,nil);end.","E_IO");
    for(const auto* source:{"begin WriteLines('x',Seq(1));end.","begin WriteLines('x','abc');end.","begin WriteAllLines('x',Seq('a'));end.","begin ReadAllLines('x',1251);end.","begin WriteAllLines('x',Arr(1),Encoding.UTF8);end."})compile_error(source,"E_TYPE");
    {
        std::istringstream in;std::ostringstream out;
        error([&]{abc::execute(abc::compile("begin Writeln('NEVER');WriteLines('x',Seq(1));end."),in,out);},"E_TYPE");
        require(out.str().empty(),"Invalid WriteLines type fails before output");
    }
    for(const auto* source:{"begin ReadLines('x',Encoding.UTF8);end.","begin ReadAllLines('x',Encoding.UTF8);end.","begin WriteAllLines('x',Arr('aa'),Encoding.UTF8);end.","begin WriteLines('x',Seq('aa'),Encoding.UTF8);end."}) {
        const auto program=abc::compile(source);
        for(unsigned mode=0;mode<3;++mode) {
            auto bad=program;for(auto& op:bad.code)if(op.op==abc::Op::read_lines || op.op==abc::Op::write_lines){if(mode==0)op.operand=1;if(mode==1)op.operand+=65536;if(mode==2)op.type=abc::Type::integer;}
            error([&]{abc::verify(bad);},"E_BYTECODE");
        }
    }

    result("begin WriteAllLines("+file+",Arr('one','','three'),Encoding.Unicode);var lines:=ReadLines("+file+",Encoding.ASCII);Writeln(lines.Take(2).ToArray);Writeln(lines.ToArray);end.","[one,]\n[one,,three]\n");
    result("begin var s:sequence of string:=PABCSystem.ReadLines("+file+");Writeln(s.Where(line->line<>'').ToArray);end.","[one,three]\n");
    result("begin WriteAllText("+file+",'Привет');var s:=ReadLines("+file+");DefaultEncoding:=Encoding.ASCII;Writeln(s.First,' ',s.First);end.","Привет Привет\n");
    result("begin WriteAllText("+file+",'first'#10'second');var s:=ReadLines("+file+");foreach var line in s do begin Writeln(line);break;end;Writeln(DeleteFile("+file+"));end.","first\nTrue\n");
    result("begin WriteAllText("+file+",'first');var s:=ReadLines("+file+");Writeln(s.Take(0).Count,' ',DeleteFile("+file+"));end.",
#ifdef _WIN32
        "0 False\n"
#else
        "0 True\n"
#endif
    );
    result("function FirstLine:string;begin foreach var line in ReadLines("+file+") do Exit(line);Result:='';end;begin WriteAllText("+file+",'first');Writeln(FirstLine,' ',DeleteFile("+file+"));end.","first True\n");
    result("begin WriteAllText("+file+",'first');for var i:=1 to 200 do Assert(ReadLines("+file+").First='first');Writeln(DeleteFile("+file+"));end.","True\n");
    runtime_error("begin ReadLines("+quote(directory/"missing-lines.txt")+");Writeln('NEVER');end.","E_IO");
    runtime_error("begin ReadLines("+quote(directory)+");end.","E_IO");
    runtime_error("begin ReadLines("+file+",nil);end.","E_NIL");
    for(const auto* source:{"begin Writeln('NEVER');ReadLines(1);end.","begin ReadLines('x',1251);end.","begin var a:array of string:=ReadLines('x');end."})compile_error(source,"E_TYPE");
    {std::ofstream output(path,std::ios::binary);output << "first\n" << std::string(1'048'577,'x');}
    result("begin Writeln(ReadLines("+file+").First);end.","first\n");
    runtime_error("begin Writeln(ReadLines("+file+").Count);end.","E_LIMIT");
    {std::ofstream output(path,std::ios::binary);output << std::string(1022,'a') << "🌍\r\nlast";}
    result("begin var s:=ReadLines("+file+",Encoding.UTF8);Writeln(s.First.Length,' ',RightStr(s.First,2),' ',s.Last);end.","1024 🌍 last\n");
    {std::ofstream output(path,std::ios::binary);output << std::string(1023,'a') << "\r\nlast";}
    result("begin var s:=ReadLines("+file+",Encoding.ASCII);Writeln(s.First.Length,' ',s.Count,' ',s.Last);end.","1023 2 last\n");
    {std::ofstream output(path,std::ios::binary);output << "one\ntwo\nthree";}
    {
        const auto p=abc::compile("function F(value:string):string;begin Result:=value;end;begin var s:sequence of string;end.");
        const auto type=static_cast<abc::Type>(64+std::distance(p.types.begin(),std::find_if(p.types.begin(),p.types.end(),[](const auto& t){return t.kind==abc::CompoundKind::sequence && t.element==abc::Type::string;})));
        abc::Values values{p,4096};abc::FileContext files;const abc::ExecutionOptions options;
        auto source=std::get<std::shared_ptr<abc::Aggregate>>(abc::file_read_lines(values,files,type,abc::Value{path.u16string()},nullptr,options));
        auto reader=source->sequence->file_line->reader;require(reader->is_open() && !source->sequence->started,"ReadLines opens its reader eagerly without advancing a cursor");
        auto first=abc::sequence_begin(values,source),second=abc::sequence_begin(values,source);
        require(first.get()==source.get() && second.get()!=source.get(),"First file traversal uses the enumerable instance while another clones it");
        require(abc::sequence_resume(values,first,0,options) && std::get<std::u16string>(abc::sequence_at(values,first,0,options))==u"one","First shared-reader cursor reads the first line");
        require(abc::sequence_resume(values,second,0,options) && std::get<std::u16string>(abc::sequence_at(values,second,0,options))==u"two","Overlapping file cursors consume one shared reader");
        require(std::get<std::u16string>(abc::sequence_at(values,first,0,options))==u"one","File Current is cached independently of another cursor");
        second.reset();require(!reader->is_open(),"Disposing a clone closes the shared native file handle");
        error([&]{abc::sequence_resume(values,first,1,options);},"E_IO");first.reset();
        auto restarted=abc::sequence_begin(values,source);
        require(abc::sequence_resume(values,restarted,0,options) && std::get<std::u16string>(abc::sequence_at(values,restarted,0,options))==u"one","Disposed original ReadLines can reopen its path for a fresh traversal");
        restarted.reset();require(!source->sequence->file_line->reader,"Reopened clones do not reinstall a reader in the disposed original");
        auto exceptional_source=std::get<std::shared_ptr<abc::Aggregate>>(abc::file_read_lines(values,files,type,abc::Value{path.u16string()},nullptr,options));
        auto exceptional_reader=exceptional_source->sequence->file_line->reader;
        auto mapped=abc::sequence_transform(values,type,exceptional_source,0,abc::SequenceTransform::select,options);
        values.invoke=[](std::size_t,std::span<const abc::Value>)->abc::Value{throw abc::runtime_error(abc::RuntimeError::division_zero,{});};
        error([&]{abc::sequence_query(values,mapped,abc::SequenceQuery::first,std::int32_t{0},options);},"E_DIV_ZERO");
        require(!exceptional_reader->is_open(),"A late query callback exception closes the real reader despite retained enumerable aliases");
    }
    runtime_error("begin foreach var line in ReadLines("+file+").Where(s->1 div 0=0) do Writeln(line);end.","E_DIV_ZERO");
    require(fs::remove(path),"VM exception cleanup closes real file handles before execution returns to the host");
    {std::ofstream output(path,std::ios::binary);output << "one\ntwo\nthree";}
    runtime_error("type Lines=sequence of string;begin var all:=new List<Lines>;for var i:=1 to 65 do all.Add(ReadLines("+file+"));end.","E_LIMIT");
    runtime_error("type Lines=sequence of string;begin var f:=OpenRead("+file+");var all:=new List<Lines>;for var i:=1 to 64 do all.Add(ReadLines("+file+"));end.","E_LIMIT");
    result("function ReadLines(path:string):integer:=5;begin Writeln(ReadLines('x'),' ',PABCSystem.ReadLines("+file+").First);end.","5 one\n");
    result("begin ChDir("+quote(directory)+");WriteAllText('relative.txt','root');MkDir('reader-cwd');WriteAllText('reader-cwd/relative.txt','child');var lines:=ReadLines('relative.txt');Writeln(lines.First);ChDir('reader-cwd');Writeln(lines.First);end.","root\nchild\n");
    result("begin for var i:=1 to 200 do Assert(ReadLines("+file+").First='one');Writeln(DeleteFile("+file+"));end.","True\n");
    {std::error_code cleanup_error;fs::remove(path,cleanup_error);if(cleanup_error)throw std::runtime_error("Cannot reset temporary line fixture");}
    result("begin writeln(FileExists("+file+")); WriteAllText("+file+",'Привет 🌍',Encoding.UTF8); writeln(FileExists("+file+"),' ',ReadAllText("+file+")); end.", "False\nTrue Привет 🌍\n");
    result("begin var s:string:=nil; WriteAllText("+file+",s); writeln(Length(ReadAllText("+file+"))); end.","0\n");
    result("begin var a:=new string[2]; a[0]:=nil; a[1]:='tail'; WriteAllLines("+linefile+",a); var b:=ReadAllLines("+linefile+"); writeln(Length(b),' [',b[0],'] ',b[1],' ',b[0]=nil); end.","2 [] tail False\n");
    result("begin WriteAllLines("+linefile+",Arr('alpha','beta')); var lines:=ReadAllLines("+linefile+"); writeln(Length(lines),' ',lines[0],' ',lines[1]); end.", "2 alpha beta\n");
    { std::ofstream out(path,std::ios::binary); out << "\xef\xbb\xbf" "a\r\nb\rc\n"; }
    result("begin var lines:=ReadAllLines("+file+"); writeln(Length(lines),' ',lines[0],lines[1],lines[2]); end.", "3 abc\n");
    for(bool big_endian:{false,true})for(unsigned width:{2U,4U}) {
        std::string bytes;for(auto scalar:{0xfeffU,0x41fU,0x1f30dU,13U,10U,52U,50U}) {
            auto append=[&](std::uint32_t value,unsigned unit_width){for(unsigned n=0;n<unit_width;++n)bytes.push_back(static_cast<char>(value>>((big_endian ? unit_width-1-n : n)*8)));};
            if(width==2 && scalar>0xffff){append(0xd800+((scalar-0x10000)>>10),2);append(0xdc00+((scalar-0x10000)&0x3ff),2);}else append(scalar,width);
        }
        {std::ofstream out(path,std::ios::binary);out.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));}
        result("begin Writeln(ReadAllText("+file+"));var lines:=ReadAllLines("+file+");Writeln(lines.Length,' ',lines[0],' ',lines[1]);var f:=OpenRead("+file+");Writeln(ReadString(f),' ',ReadInteger(f));Close(f);end.","П🌍\r\n42\n2 П🌍 42\nП🌍 42\n");
        result("uses FilesOperations;begin var s:=ReadFileToEnd("+file+");Writeln(Pos('П🌍',s)>0,' ',Pos('42',s)>0);end.","True True\n");
    }
    { std::ofstream out(path,std::ios::binary); out << "\xff"; }
    result("begin Writeln(ReadAllText("+file+"));end.","я\n");
    result("begin DefaultEncoding:=Encoding.UTF8;Writeln(ReadAllText("+file+"));end.","�\n");
    runtime_error("begin writeln(ReadAllText("+quote(directory/"missing.txt")+")); end.", "E_IO");
    runtime_error("begin WriteAllText("+quote(directory/"missing"/"file.txt")+",'x'); end.", "E_IO");
    { std::ofstream out(path,std::ios::binary); out << std::string(1'048'577,'x'); }
    runtime_error("begin writeln(ReadAllText("+file+")); end.", "E_LIMIT");
    const auto home=fs::current_path();
    const auto base=quote(directory), child=quote(directory/fs::path(u8"Вложенная папка")), deep=quote(directory/fs::path(u8"Вложенная папка")/"deep");
    result("begin writeln(CreateDir("+deep+"),' ',CreateDir("+child+")); writeln(SetCurrentDir("+child+"),' ',GetDir=GetCurrentDir()); WriteAllText('local.txt','local'); writeln(FileExists('local.txt'),' ',ReadAllText('local.txt')); WriteAllLines('lines.txt',Arr('alpha','beta')); var lines:=ReadAllLines('lines.txt'); writeln(Length(lines),' ',lines[1]); end.","True True\nTrue True\nTrue local\n2 beta\n");
    require(fs::current_path()==home,"Program current directory does not change the host current directory");
    require(fs::exists(directory/fs::path(u8"Вложенная папка")/"local.txt"),"Relative writes use the program directory");
    result("begin ChDir("+child+"); writeln(SetCurrentDir('missing'),' ',FileExists('local.txt')); writeln(RemoveDir('.'),' ',DeleteFile('.'),' ',FileExists('.')); RmDir('deep'); writeln(DeleteFile('local.txt'),' ',DeleteFile('local.txt')); end.","False True\nFalse False False\nTrue False\n");
    result("begin ChDir("+base+"); writeln(RemoveDir('Вложенная папка'),' ',CreateDir('folder-as-file.txt'),' ',DeleteFile('folder-as-file.txt')); end.","False True False\n");
    result("begin ChDir("+base+"); RmDir('folder-as-file.txt'); ChDir('Вложенная папка'); writeln(DeleteFile('lines.txt')); ChDir('..'); writeln(RemoveDir('Вложенная папка'),' ',RemoveDir('Вложенная папка')); end.","True\nTrue False\n");
    require(fs::current_path()==home,"Nested ChDir operations remain local to one execution");
    result("begin writeln(CreateDir("+file+"),' ',SetCurrentDir("+file+"),' ',RemoveDir("+file+")); end.","False False False\n");
    result("begin writeln(CreateDir(nil),' ',RemoveDir(nil),' ',DeleteFile(nil),' ',SetCurrentDir(nil)); writeln(CreateDir(''),' ',RemoveDir(''),' ',SetCurrentDir('')); end.","False False False False\nFalse False False\n");
    runtime_error("begin MkDir(nil); end.","E_IO");
    runtime_error("begin ChDir("+quote(directory/"missing")+"); end.","E_IO");
    runtime_error("begin RmDir("+file+"); end.","E_IO");
    runtime_error("begin MkDir("+file+"); end.","E_IO");
    runtime_error("begin ChDir("+base+"); Writeln(1 div 0); end.","E_DIV_ZERO");
    require(fs::current_path()==home,"Runtime failure cannot leak a changed directory into the host");
    const auto selected=quote(directory/"selected-empty");
#ifdef _WIN32
    result("begin MkDir("+selected+"); ChDir("+selected+"); writeln(RemoveDir('.')); end.","False\n");
    result("begin writeln(RemoveDir("+selected+")); end.","True\n");
#else
    runtime_error("begin MkDir("+selected+"); ChDir("+selected+"); RmDir(GetDir); Writeln(GetDir); end.","E_IO");
#endif
    result("begin writeln(GetDir=GetCurrentDir()); end.","True\n");
    result("begin var p:string; Readln(p); writeln(CreateDir(p),' ',RemoveDir(p),' ',DeleteFile(p),' ',SetCurrentDir(p)); end.","False False False False\n",std::string("bad\0path\n",9));
    try { (void)run("begin\n RmDir("+quote(directory/"missing")+");\nend."); require(false,"Expected directory failure"); }
    catch (const abc::Error& caught) {
        require(caught.code=="E_IO" && caught.location.line==2 && std::string(caught.what())=="Directory operation failed"
            && caught.russian=="Не удалось выполнить операцию с каталогом","Directory error has source location and both languages");
    }
    compile_error("begin writeln(GetDir(1)); end.","E_TYPE");
    compile_error("begin MkDir(1); end.","E_TYPE");
    compile_error("begin var n:integer:=GetCurrentDir; end.","E_TYPE");
    compile_error("begin var b:boolean:=ChDir('x'); end.","E_TYPE");
    compile_error("begin var s:=ChangeFileNameExtension('x',1); end.","E_TYPE");
    compile_error("begin MkDir("+quote(directory/"must-not-exist")+"); if false then begin var n:integer:='bad'; end; end.","E_TYPE");
    require(!fs::exists(directory/"must-not-exist"),"All types are checked before directory effects");
    compile_error("begin WriteAllLines('file',Arr(1,2)); end.", "E_TYPE");
    compile_error("begin var x:=WriteAllText('file','x'); end.", "E_TYPE");

    const auto moves=quote(directory/"moves");
    result("begin MkDir("+moves+"); ChDir("+moves+"); WriteAllText('from.txt','source'); writeln(RenameFile('from.txt','renamed.txt'),' ',FileExists('from.txt'),' ',ReadAllText('renamed.txt')); writeln(RenameFile('renamed.txt','./renamed.txt')); end.","True False source\nTrue\n");
    result("begin ChDir("+moves+"); WriteAllText('occupied.txt','target'); writeln(RenameFile('renamed.txt','occupied.txt'),' ',ReadAllText('renamed.txt'),' ',ReadAllText('occupied.txt')); MkDir('occupied-dir'); writeln(RenameFile('renamed.txt','occupied-dir'),' ',ReadAllText('renamed.txt')); end.","False source target\nFalse source\n");
    result("begin ChDir("+moves+"); writeln(RenameFile('missing.txt','new.txt'),' ',RenameFile('missing.txt','missing.txt'),' ',RenameFile('renamed.txt','missing/target.txt')); writeln(FileExists('renamed.txt')); end.","False False False\nTrue\n");
    result("begin ChDir("+moves+"); MkDir('from-dir/child'); WriteAllText('from-dir/child/note.txt','inside'); writeln(RenameFile('from-dir','bad-dir')); writeln(RenameDirectory('from-dir','renamed-dir'),' ',ReadAllText('renamed-dir/child/note.txt')); writeln(RenameDirectory('renamed-dir','renamed-dir'),' ',RenameDirectory('renamed-dir','occupied-dir'),' ',RenameDirectory('renamed-dir','occupied.txt')); writeln(ReadAllText('renamed-dir/child/note.txt'),' ',ReadAllText('occupied.txt')); end.","False\nTrue inside\nFalse False False\ninside target\n");
    result("begin ChDir("+moves+"); writeln(RenameDirectory('renamed-dir','renamed-dir/child/subdir'),' ',RenameDirectory('missing-dir','new-dir'),' ',RenameDirectory('renamed-dir','missing-parent/new-dir')); writeln(RenameDirectory('renamed.txt','via-directory.txt'),' ',ReadAllText('via-directory.txt')); end.","False False False\nTrue source\n");
    result("begin ChDir("+moves+"); WriteAllText('имя''файла.txt','данные 🌍',Encoding.UTF8); writeln(RenameFile('имя''файла.txt','новое имя.txt'),' ',ReadAllText('новое имя.txt')); MkDir('старое имя'); writeln(RenameDirectory('старое имя','новое имя')); end.","True данные 🌍\nTrue\n");
    result("begin ChDir("+moves+"); WriteAllText('case.txt','case'); MkDir('case-dir'); writeln(RenameFile('case.txt','CASE.txt'),' ',RenameDirectory('case-dir','CASE-DIR')); end.","True True\n");
    bool file_case=false, directory_case=false;
    for (const auto& entry:fs::directory_iterator(directory/"moves")) {
        if (entry.path().filename()=="CASE.txt") file_case=true;
        if (entry.path().filename()=="CASE-DIR") directory_case=true;
    }
    require(file_case && directory_case,"Case-only rename changes the stored file and directory names");
    result("begin writeln(RenameFile(nil,'x'),' ',RenameFile('x',nil),' ',RenameDirectory(nil,'x'),' ',RenameDirectory('x',nil)); writeln(RenameFile('','x'),' ',RenameFile('x',''),' ',RenameDirectory('','x'),' ',RenameDirectory('x','')); end.","False False False False\nFalse False False False\n");
    result("begin ChDir("+moves+"); var p:string; Readln(p); writeln(RenameFile('via-directory.txt',p),' ',RenameFile(p,'x'),' ',RenameDirectory('renamed-dir',p),' ',RenameDirectory(p,'x')); writeln(FileExists('via-directory.txt')); end.","False False False False\nTrue\n",std::string("bad\0path\n",9));
    const auto binary=directory/"moves"/"binary.bin", renamed_binary=directory/"moves"/"renamed.bin";
    const std::string binary_data=std::string("\0\xff\x80",3)+std::string(1'048'577,'x');
    { std::ofstream out(binary,std::ios::binary); out.write(binary_data.data(),static_cast<std::streamsize>(binary_data.size())); }
    result("begin writeln(RenameFile("+quote(binary)+","+quote(renamed_binary)+")); end.","True\n");
    { std::ifstream in(renamed_binary,std::ios::binary); const std::string moved((std::istreambuf_iterator<char>(in)),{});
      require(!fs::exists(binary) && moved==binary_data,"Rename preserves arbitrary binary bytes without the text IO limit"); }
    std::error_code link_error;
    { std::ofstream out(directory/"moves"/"hard-source.txt"); out << "hard"; }
    fs::create_hard_link(directory/"moves"/"hard-source.txt",directory/"moves"/"hard-link.txt",link_error);
    if (!link_error) {
#ifdef _WIN32
        result("begin ChDir("+moves+"); writeln(RenameFile('hard-source.txt','hard-link.txt')); end.","True\n");
        require(!fs::exists(directory/"moves"/"hard-source.txt") && fs::exists(directory/"moves"/"hard-link.txt"),"Windows removes the source name when moving onto the same file's hard link");
#else
        result("begin ChDir("+moves+"); writeln(RenameFile('hard-source.txt','hard-link.txt')); end.","True\n");
        require(fs::exists(directory/"moves"/"hard-source.txt") && fs::exists(directory/"moves"/"hard-link.txt"),"Unix same-inode rename leaves both hard links present");
#endif
    }
    fs::create_symlink("via-directory.txt",directory/"moves"/"link-a",link_error);
    if (!link_error) {
        fs::create_symlink("via-directory.txt",directory/"moves"/"link-b",link_error);
        if (!link_error) result("begin ChDir("+moves+"); writeln(RenameFile('link-a','link-b'),' ',RenameFile('link-a','moved-link'),' ',ReadAllText('moved-link')); end.","False True source\n");
        fs::create_symlink("absent-target",directory/"moves"/"broken-link",link_error);
        if (!link_error) result("begin ChDir("+moves+"); writeln(RenameFile('via-directory.txt','broken-link')); end.","False\n");
    }
    result("begin MkDir("+moves+"+'/selected/child'); ChDir("+moves+"+'/selected/child'); WriteAllText('inside.txt','selected'); end.","");
#ifdef _WIN32
    result("begin ChDir("+moves+"+'/selected/child'); writeln(RenameDirectory('.','../renamed-child'),' ',RenameDirectory('..','../../renamed-parent'),' ',FileExists('inside.txt')); end.","False False True\n");
    const auto locked_path=directory/"moves"/"via-directory.txt";
    const auto locked=::CreateFileW(locked_path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    require(locked!=INVALID_HANDLE_VALUE,"Open file without delete sharing for rename test");
    if (locked!=INVALID_HANDLE_VALUE) {
        result("begin ChDir("+moves+"); writeln(RenameFile('via-directory.txt','locked-destination'),' ',RenameDirectory('via-directory.txt','locked-destination')); end.","False False\n");
        ::CloseHandle(locked);
    }
#else
    result("begin ChDir("+moves+"+'/selected/child'); writeln(RenameDirectory('.','../renamed-child'),' ',FileExists('inside.txt')); writeln(RenameDirectory('..','../../renamed-parent'),' ',FileExists('inside.txt'),' ',SetCurrentDir(GetDir)); end.","True True\nTrue True True\n");
#endif
    require(fs::current_path()==home,"Renaming the program directory does not change the host cwd");
#ifdef __linux__
    // /dev/shm normally provides a second, writable filesystem in Linux CI.
    struct stat local_volume{}, shared_volume{};
    if (::stat(directory.c_str(),&local_volume)==0 && ::stat("/dev/shm",&shared_volume)==0
        && local_volume.st_dev!=shared_volume.st_dev) {
        const auto shared=fs::path("/dev/shm")/directory.filename();
        std::error_code shared_error;
        if (fs::create_directory(shared,shared_error) && !shared_error) {
            Cleanup cleanup_shared{shared,fs::path("/dev/shm")};
            const auto cross_source=directory/"cross-device.bin", cross_target=shared/"cross-device.bin";
            { std::ofstream out(cross_source,std::ios::binary); out.write(binary_data.data(),static_cast<std::streamsize>(binary_data.size())); }
            result("begin writeln(RenameFile("+quote(cross_source)+","+quote(cross_target)+")); end.","True\n");
            { std::ifstream in(cross_target,std::ios::binary); const std::string copied((std::istreambuf_iterator<char>(in)),{});
              require(!fs::exists(cross_source) && copied==binary_data,"Cross-filesystem rename copies binary bytes then removes the source"); }
            fs::create_directory(directory/"cross-directory");
            result("begin writeln(RenameDirectory("+quote(directory/"cross-directory")+","+quote(shared/"cross-directory")+")); end.","False\n");
            require(fs::exists(directory/"cross-directory") && !fs::exists(shared/"cross-directory"),"Cross-filesystem directory rename does not copy the tree");
            result("begin WriteAllText("+quote(cross_source)+",'source'); WriteAllText("+quote(cross_target)+",'target'); writeln(RenameFile("+quote(cross_source)+","+quote(cross_target)+"),' ',ReadAllText("+quote(cross_source)+"),' ',ReadAllText("+quote(cross_target)+")); end.","False source target\n");
        }
    }
#endif
    error([&] { (void)run("begin RenameFile("+quote(directory/"moves"/"via-directory.txt")+","+quote(directory/"moves"/"must-not-move")+"); var n:integer:='bad'; end."); },"E_TYPE");
    require(fs::exists(directory/"moves"/"via-directory.txt") && !fs::exists(directory/"moves"/"must-not-move"),"Type errors are rejected before rename effects");
    compile_error("begin Writeln(RenameFile('x',1)); end.","E_TYPE");
    compile_error("begin Writeln(RenameDirectory(1,'x')); end.","E_TYPE");
    compile_error("begin Writeln(RenameFile('x')); end.","E_TYPE");
    compile_error("begin var n:integer:=RenameDirectory('x','y'); end.","E_TYPE");
}

void file_extensions() {
    result("begin writeln(ChangeFileNameExtension('report.old.txt','dat'),' ',ChangeFileNameExtension('report','txt')); end.","report.old.dat report.txt\n");
    result("begin writeln('[',ChangeFileNameExtension('.hidden','.txt'),'] [',ChangeFileNameExtension('a.b.c',''),'] [',ChangeFileNameExtension('a.b.c',nil),']'); end.","[.txt] [a.b.] [a.b]\n");
    result("begin writeln('[',ChangeFileNameExtension('a/','.txt'),'] [',ChangeFileNameExtension('','.txt'),'] [',ChangeFileNameExtension(nil,'.txt'),']'); end.","[a/.txt] [] [nil]\n");
    result("begin writeln(ChangeFileNameExtension('dir.ext/file','.txt'),' ',ChangeFileNameExtension('dir.ext/file',nil)); end.","dir.ext/file.txt dir.ext/file\n");
    result("begin writeln(ChangeFileNameExtension('Каталог/Документ.старое','новое'),' ',ChangeFileNameExtension('nil','.txt')); end.","Каталог/Документ.новое nil.txt\n");
    result("begin writeln(ChangeFileNameExtension(nil,nil)=nil,' ',ChangeFileNameExtension('','')=''); end.","True True\n");
    runtime_error("begin var s:string:='x'; var i:=0; while i<20 do begin s:=s+s; Inc(i); end; Writeln(ChangeFileNameExtension(s,'.txt')); end.","E_LIMIT");
    auto program=abc::compile("begin Writeln(GetDir); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::call_builtin) { instruction.type=abc::Type::integer; break; }
    error([&] { abc::verify(program); },"E_BYTECODE");
}

void text_files() {
    namespace fs=std::filesystem;
    const auto root=fs::temp_directory_path();
    const auto directory=root/fs::path("ABC native text "+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!fs::create_directory(directory)) throw std::runtime_error("Cannot create text-file test directory");
    struct Cleanup {
        fs::path path,root;
        ~Cleanup() {
            std::error_code error;
            const auto target=fs::weakly_canonical(path,error), parent=fs::weakly_canonical(root,error);
            if (!error && target.parent_path()==parent && target.filename().generic_u8string().starts_with(u8"ABC native text ")) fs::remove_all(target,error);
        }
    } cleanup{directory,root};
    auto quote=[](const fs::path& path, bool native=false) {
        const auto bytes=native ? path.u8string() : path.generic_u8string(); std::string result="'";
        for (auto c:bytes) { result+=static_cast<char>(c); if (c==u8'\'') result+='\''; }
        return result+"'";
    };
    const auto file=quote(directory/"text.txt"), other=quote(directory/"other.txt");
    result("begin WriteAllText("+file+",'Привет 🌍');Writeln(ReadAllText("+file+"));end.","Привет ??\n");
    {std::ifstream in(directory/"text.txt",std::ios::binary);const std::string bytes((std::istreambuf_iterator<char>(in)),{});require(bytes=="\xcf\xf0\xe8\xe2\xe5\xf2 ??","DefaultEncoding initializes native text files to CP1251");}
    result("begin DefaultEncoding:=Encoding.Unicode;WriteAllText("+file+",'Привет 🌍');DefaultEncoding:=Encoding.ASCII;Writeln(ReadAllText("+file+"));end.","Привет 🌍\n");
    for(const auto code:{1251,65001,1200,1201,12000,12001,20127}) {
        const auto e="Encoding.GetEncoding("+std::to_string(code)+")";
        const auto text=code==1251 || code==20127 ? "abc" : "Я🌍";
        result("begin var f:=OpenWrite("+file+","+e+");f.Write('"+text+"');f.Close;var g:=OpenRead("+file+","+e+");Writeln(g.ReadToEnd);g.Close;end.",std::string(text)+"\n");
        result("begin var f:Text;Rewrite(f,"+file+","+e+");Write(f,'"+text+"');Close(f);Reset(f,"+file+","+e+");Writeln(f.ReadToEnd);f.Close;Append(f,"+file+","+e+");f.Write('!');f.Close;f.Reset("+e+");Writeln(f.ReadToEnd);f.Close;end.",std::string(text)+"\n"+text+"!\n");
    }
    result("begin DefaultEncoding:=Encoding.UTF8;var f:=OpenWrite("+file+");DefaultEncoding:=Encoding.ASCII;f.Write('Я🌍');f.Close;Writeln(ReadAllText("+file+"));end.","Я🌍\n");
    result("begin var f:=OpenWrite("+file+",Encoding.UTF8);f.Write('Я');DefaultEncoding:=nil;f.Rewrite(nil);f.Write('🌍');f.Close;DefaultEncoding:=Encoding.ASCII;Writeln(ReadAllText("+file+"));end.","Я🌍\n");
    result("begin var f:Text;Assign(f,"+file+");f.Rewrite(Encoding.Unicode);f.Write('Я');f.Flush;f.Close;f.Reset(Encoding.ASCII);Writeln(f.ReadToEnd);f.Close;end.","Я\n");
#ifdef _WIN32
    runtime_error("begin var f:=OpenWrite("+file+");f.Append(Encoding.ASCII);end.","E_IO");
#endif
    for(const auto& operation:{"ReadAllText("+file+")","WriteAllText("+file+",'x')","OpenRead("+file+")","OpenWrite("+file+")"})runtime_error("begin DefaultEncoding:=nil;"+operation+";end.","E_NIL");
    runtime_error("begin var f:Text;Assign(f,"+file+");f.Reset(nil);end.","E_NIL");
    runtime_error("begin var f:Text;f.Reset(nil);end.","E_IO");
    result("begin var f:=OpenWrite("+file+",Encoding.Unicode);f.Close;var g:=OpenAppend("+file+",Encoding.Unicode);g.Write('Я');g.Close;Writeln(ReadAllText("+file+"));end.","Я\n");
    {std::ifstream in(directory/"text.txt",std::ios::binary);const std::string bytes((std::istreambuf_iterator<char>(in)),{});require(bytes=="\xff\xfe\x2f\x04","Text emits one Unicode preamble even for empty initial write and later append");}
    {std::ofstream out(directory/"text.txt",std::ios::binary);out << "17 word rest\r\nnext\n" << std::string(1'048'577,'x');}
    result("begin var f:=OpenRead("+file+");Writeln(f.ReadInteger,' [',f.ReadWord,'] [',f.ReadlnString,'] ',f.ReadlnString);f.Close;end.","17 [word] [ rest] next\n");
    runtime_error("begin var f:=OpenRead("+file+");Writeln(f.ReadToEnd);end.","E_LIMIT");
    {std::ofstream out(directory/"text.txt",std::ios::binary);out << "\xef\xbb\xbf" << std::string(1019,'a');constexpr char tail[]="🌍\r\n42\0\0\n";out.write(tail,sizeof tail-1);}
    result("begin var f:=OpenRead("+file+",Encoding.UTF8);var s:string;Read(f,s);Writeln(s.Length,' ',RightStr(s,2),' ',f.Eoln);f.Readln;Writeln(f.ReadlnInteger,' ',f.Eof);f.Close;f.Reset(Encoding.UTF8);Writeln(f.ReadString.Length,' ',f.ReadlnInteger,' ',f.Eof);f.Close;end.","1021 🌍 True\n42 True\n1021 42 True\n");
    result("begin WriteAllText("+file+",'a'#13#10'b'#0'c',Encoding.Unicode);var f:=OpenRead("+file+");Writeln(f.ReadChar);var rest:=f.ReadToEnd;Writeln(rest.Length,' ',Ord(rest[4]),' ',f.Eof);f.Close;end.","a\n5 0 True\n");
    result("begin WriteAllText("+file+",'Я');var f:=OpenRead("+file+");Writeln(f.ReadString);DefaultEncoding:=Encoding.ASCII;f.Reset;Writeln(f.ReadString);f.Close;end.","Я\n?\n");
    {
        abc::FileContext files;auto text=std::make_shared<abc::TextFile>();abc::text_assign(files,*text,abc::Value{(directory/"text.txt").u16string()},{});abc::text_open(files,text,0,{});
        const auto original=text->reader;require(original && original->is_open(),"Text owns a real open incremental reader");
        auto nil=std::make_shared<abc::Aggregate>();nil->type=abc::Type::invalid;nil->nil=true;const abc::Value encoding{nil};
        error([&]{abc::text_open(files,text,0,{},&encoding);},"E_NIL");
        require(!original->is_open(),"Reset closes the old reader before validating its replacement encoding");
        error([&]{abc::text_read_end(*text,{});},"E_IO");
        text->close({});require(!text->reader,"Close clears a retained already-closed reader after failed Reset");
    }
#ifdef _WIN32
    runtime_error("begin var f:=OpenWrite("+file+");f.Write('abc');f.Reset;end.","E_IO");
#else
    result("begin var f:=OpenWrite("+file+");f.Write('abc');f.Reset;Writeln(f.ReadToEnd);f.Close;end.","abc\n");
#endif
    result("begin WriteAllText("+file+",'aa'#10'bb'#10'cc'#10);var f:=OpenRead("+file+");var s:sequence of string:=f.Lines;Writeln(s.ToArray);Writeln(s.First,' ',s.First,' ',f.ReadString);f.Close;end.","[aa,bb,cc]\naa bb cc\n");
    result("begin WriteAllText("+file+",'a'#10'b'#10'c'#10);var f:=OpenRead("+file+");Writeln(f.ReadChar);Writeln(f.Lines().ToArray);f.Close;end.","a\n[,b,c,a,b,c]\n");
    result("begin WriteAllText("+file+",'hello',Encoding.UTF8);var f:=OpenRead("+file+",Encoding.UTF8);Writeln(f.Lines.Single);var replay:=f.Lines.First;Writeln(Ord(replay[1]),' ',replay.Length);f.Close;end.","hello\n65279 6\n");
    result("begin var f:Text;var s:=f.Lines;Writeln(s.Take(0).Count);end.","0\n");
    runtime_error("begin var f:Text;f.Lines.First;end.","E_NIL");
    runtime_error("begin var f:Text:=nil;var s:=f.Lines;end.","E_NIL");
    result("begin WriteAllText("+file+",'abc'#10'def'#10);var f:=OpenRead("+file+");Writeln(f.ReadChar);Writeln(f.Lines.Take(0).Count,' ',f.ReadChar);f.Close;end.","a\n0 b\n");
    result("begin WriteAllText("+file+",'one'#10'two'#10);var f:=OpenRead("+file+");var alias:=f;var lines:=f.Lines;f:=new Text;Writeln(lines.First);alias.Close;end.","one\n");
    result("begin WriteAllText("+file+",'one'#10);var f:=OpenRead("+file+");var s:=f.Lines;Reset(f,"+file+");Writeln(s.First);f.Close;end.","one\n");
    result("begin WriteAllText("+file+",'first'#10'stale'#10);WriteAllText("+other+",'fresh'#10);var f:=OpenRead("+file+");foreach var line in f.Lines do begin Writeln(line);if line='first' then Reset(f,"+other+");end;f.Close;end.","first\nfresh\n");
    runtime_error("begin WriteAllText("+file+",'one');var f:=OpenRead("+file+");var s:=f.Lines;f.Close;s.First;end.","E_NIL");
    runtime_error("begin WriteAllText("+file+",'one'#10'two');var f:=OpenRead("+file+");foreach var line in f.Lines do f.Close;end.","E_IO");
    result("begin WriteAllText("+file+",'one'#10'two');var f:=OpenRead("+file+");foreach var line in f.Lines do break;Writeln(DeleteFile("+file+"));f.Close;Writeln(DeleteFile("+file+"));end.",
#ifdef _WIN32
        "False\nTrue\n"
#else
        "True\nFalse\n"
#endif
    );
    result("begin WriteAllText("+file+",'one'#10'two');var f:=OpenRead("+file+");Writeln(f.Lines.First);Writeln(f.ReadString);f.Close;end.","one\ntwo\n");
    result("begin WriteAllText("+file+",'');var f:=OpenRead("+file+");Writeln(f.Lines.FirstOrDefault=nil,' ',f.Lines.Count);f.Close;end.","True 0\n");
    result("var f:Text;var calls:integer;function SelectFile:Text;begin Inc(calls);Result:=f;end;begin WriteAllText("+file+",'one'#10);f:=OpenRead("+file+");var s:=SelectFile().Lines;Writeln(calls,' ',s.First,' ',calls);f.Close;end.","1 one 1\n");
    compile_error("begin Writeln('NEVER');var f:Text;f.Lines(1);end.","E_TYPE");
    compile_error("begin var f:Text;var a:array of integer:=f.Lines;end.","E_TYPE");
    {
        const auto p=abc::compile("begin var f:Text;var s:=f.Lines;end.");
        for(unsigned mode=0;mode<3;++mode){auto bad=p;for(auto& op:bad.code)if(op.op==abc::Op::text_lines){if(mode==0)op.type=abc::Type::integer;if(mode==1)op.operand=1;if(mode==2)bad.types[static_cast<unsigned>(op.type)-64].element=abc::Type::integer;}error([&]{abc::verify(bad);},"E_BYTECODE");}
    }
    {
        const auto p=abc::compile("begin var s:sequence of string;end.");
        const auto type=static_cast<abc::Type>(64+std::distance(p.types.begin(),std::find_if(p.types.begin(),p.types.end(),[](const auto& t){return t.kind==abc::CompoundKind::sequence && t.element==abc::Type::string;})));
        {std::ofstream out(directory/"text.txt",std::ios::binary);out << "aa\nbb\ncc\n";}
        abc::FileContext files;auto text=std::make_shared<abc::TextFile>();abc::text_assign(files,*text,abc::Value{(directory/"text.txt").u16string()},{});abc::text_open(files,text,0,{});
        abc::Values values{p,4096};const abc::ExecutionOptions options;
        auto source=std::get<std::shared_ptr<abc::Aggregate>>(abc::text_lines_sequence(values,type,abc::Value{text}));
        auto first=abc::sequence_begin(values,source),second=abc::sequence_begin(values,source);const auto reader=text->reader;
        require(abc::sequence_resume(values,first,0,options) && std::get<std::u16string>(abc::sequence_at(values,first,0,options))==u"aa","Text.Lines starts from the existing reader");
        require(abc::sequence_resume(values,second,0,options) && std::get<std::u16string>(abc::sequence_at(values,second,0,options))==u"bb","Overlapping Text.Lines cursors share the retained character buffer");
        first.reset();require(reader->is_open(),"Disposing Text.Lines leaves the Text reader open");
        require(abc::sequence_resume(values,second,1,options) && std::get<std::u16string>(abc::sequence_at(values,second,1,options))==u"cc","Disposing one Text.Lines cursor does not invalidate another");
        second.reset();text->close({});require(!reader->is_open(),"Only Text.Close disposes its owned reader");
    }
    result("begin WriteAllText("+other+",'seed');var f:=OpenWrite("+file+",Encoding.ASCII);f.Write('lost');Append(f,"+other+",Encoding.ASCII);f.Write('kept');f.Close;Writeln(ReadAllText("+file+")='',' ',ReadAllText("+other+"));end.","True seedkept\n");
    result("begin WriteAllText("+file+",'reader');WriteAllText("+other+",'seed');var f:=OpenRead("+file+");Append(f,"+other+",Encoding.ASCII);Writeln(f.ReadString);f.Write('lost');f.Close;Writeln(ReadAllText("+other+"));end.","reader\nseed\n");
#ifdef _WIN32
    result("begin WriteAllText("+file+",'reader');WriteAllText("+other+",'seed');var f:=OpenRead("+file+");Append(f,"+other+");Writeln(DeleteFile("+file+"),' ',DeleteFile("+other+"));f.Close;Writeln(DeleteFile("+file+"),' ',DeleteFile("+other+"));end.","False False\nTrue True\n");
    result("begin WriteAllText("+other+",'other');var f:=OpenWrite("+file+");Assign(f,"+other+");f.Rewrite;Writeln(DeleteFile("+file+"),' ',DeleteFile("+other+"));f.Close;Writeln(DeleteFile("+file+"));end.","False True\nTrue\n");
#endif
    // Independent StreamWriter/FileStream reference boundaries: 1024 UTF16 units over 4096 bytes.
    for(const auto count:{0U,1023U,1024U,1025U,4096U,4097U,5120U,5121U}) {
        abc::FileContext files;auto text=std::make_shared<abc::TextFile>();
        abc::text_assign(files,*text,abc::Value{(directory/"text.txt").u16string()},{});abc::text_open(files,text,1,{});
        const auto writer=text->writer;abc::text_write(*text,std::u16string(count,u'a'),{});
        const auto emitted=count ? ((count-1)/1024)*1024 : 0;
        const auto visible=emitted>4096 ? 4096U : 0U;
        require(fs::file_size(directory/"text.txt")==visible,"Text preserves character and byte buffer boundaries before Flush");
        abc::text_open(files,text,1,{});
        require(fs::file_size(directory/"text.txt")==emitted,"Rewrite flushes byte buffers while retaining the character buffer");
        abc::text_write(*text,u"Z",{});text->close({});
        const auto retained=count-emitted;
        std::string expected(std::max<std::size_t>(emitted,retained+1),'a');expected[retained]='Z';
        std::ifstream in(directory/"text.txt",std::ios::binary);const std::string bytes((std::istreambuf_iterator<char>(in)),{});
        require(bytes==expected,"Rewrite preserves retained characters and existing file tail");
        require(!writer->is_open(),"Text Close closes an observed native writer handle");
    }
    for(const auto code:{1251,65001,1200,1201,12000,12001,20127})for(const auto prefix:{1023,1024,2047,4095}) {
        const auto e="Encoding.GetEncoding("+std::to_string(code)+")";
        result("begin var f:=OpenWrite("+file+","+e+");f.Write(StringOfChar('a',"+std::to_string(prefix)+"),#55356);f.Write(#57101);f.Close;var s:=ReadAllText("+file+","+e+");Writeln(s.Length,' ',RightStr(s,2));end.",
            std::to_string(prefix+2)+" "+(code==1251 || code==20127 ? "??" : "🌍")+"\n");
    }
    result("begin var f:=OpenWrite("+file+",Encoding.UTF8);f.Write(#55356);f.Flush;f.Write(#57101);f.Close;Writeln(ReadAllText("+file+"));end.","��\n");
    result("begin WriteAllText("+file+",'abc');var f:=OpenAppend("+file+");f.Write('Z');f.Close;Writeln(ReadAllText("+file+"));end.","abcZ\n");
    runtime_error("begin WriteAllText("+file+",'abc');var f:=OpenAppend("+file+");f.Write('Z');f.Rewrite;end.","E_IO");
    result("begin WriteAllText("+file+",'');var f:=OpenAppend("+file+");f.Write('abc');f.Rewrite;f.Write('Z');f.Close;Writeln(ReadAllText("+file+"));end.","abcZ\n");
#ifdef _WIN32
    runtime_error("begin WriteAllText("+file+",'abc');var f:=OpenRead("+file+");f.Rewrite;end.","E_IO");
    runtime_error("begin WriteAllText("+file+",'abc');var f:=OpenRead("+file+");f.Append;end.","E_IO");
    runtime_error("begin var f:=OpenWrite("+file+");var g:=OpenWrite("+file+");end.","E_IO");
    runtime_error("begin var f:=OpenWrite("+file+");f.Write('abc');f.Flush;var g:=OpenRead("+file+");end.","E_IO");
#else
    result("begin WriteAllText("+file+",'abc');var f:=OpenRead("+file+");f.Rewrite;f.Write('XYZ');f.Close;Writeln(ReadAllText("+file+"));end.","XYZ\n");
    result("begin var f:=OpenWrite("+file+");f.Write('lost');f.Append(Encoding.ASCII);f.Write('kept');f.Close;Writeln(ReadAllText("+file+"));end.","kept\n");
    result("begin WriteAllText("+file+",'abc');var f:=OpenRead("+file+");f.Append;Writeln(f.ReadString);f.Write('lost');f.Close;Writeln(ReadAllText("+file+"));end.","abc\nabc\n");
    runtime_error("begin WriteAllText("+file+",'abc');var f:=OpenRead("+file+");f.Append;f.SeekEof;end.","E_IO");
    runtime_error("begin WriteAllText("+file+",'abc');var f:=OpenRead("+file+");f.Append;f.SeekEoln;end.","E_IO");
    result("begin WriteAllText("+file+",'abc');var f:=OpenRead("+file+");f.Append;Writeln(f.Eof,' ',f.Eoln);f.Write('Z');f.Flush;f.Close;Writeln(ReadAllText("+file+"));end.","False False\nabcZ\n");
    result("begin WriteAllText("+file+",'abc');var f:=OpenRead("+file+");f.Append;f.Reset;f.Write('Z');f.Flush;Writeln(f.ReadToEnd);f.Close;Writeln(ReadAllText("+file+"));end.","abcZ\nabcZ\n");
#endif
    {
        abc::FileContext files;auto text=std::make_shared<abc::TextFile>();
        abc::text_assign(files,*text,abc::Value{(directory/"text.txt").u16string()},{});abc::text_open(files,text,0,{});
        const auto reader=text->reader;
#ifdef _WIN32
        error([&]{abc::text_open(files,text,1,{});},"E_IO");
        require(reader->is_open() && text->reader==reader,"Failed Rewrite retains the original reader");
        error([&]{abc::text_open(files,text,2,{});},"E_IO");
        require(reader->is_open() && text->reader==reader && !text->writer,"Failed Append retains the original reader");
#else
        abc::text_open(files,text,2,{});const auto writer=text->writer;
        require(reader->is_open() && writer->is_open(),"Append retains simultaneous native reader and writer on Unix");
        abc::text_write(*text,u"unflushed",{});text->close({});
        require(!reader->is_open() && !writer->is_open(),"Reader-priority Close releases both native handles on Unix");
#endif
        if(text->reader)text->close({});
    }
#ifdef _WIN32
    runtime_error("begin var f:=OpenWrite("+file+");f.Write('abc');f.Flush;Writeln(ReadAllText("+file+"));end.","E_IO");
    runtime_error("begin var f:=OpenWrite("+file+");f.Write('abc');f.Flush;Writeln(ReadAllLines("+file+"));end.","E_IO");
    {
        struct NativeHandle {HANDLE value;~NativeHandle(){if(value!=INVALID_HANDLE_VALUE)::CloseHandle(value);}};
        abc::FileContext files;
        NativeHandle writer{::CreateFileW((directory/"text.txt").c_str(),GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr)};
        require(writer.value!=INVALID_HANDLE_VALUE,"Create independent native writer for whole-file sharing test");
        if(writer.value!=INVALID_HANDLE_VALUE) {
            error([&]{abc::read_text_file(files,(directory/"text.txt").u16string(),{});},"E_IO");
            error([&]{abc::write_text_file(files,(directory/"text.txt").u16string(),u"blocked",{});},"E_IO");
        }
    }
    {
        struct NativeHandle {HANDLE value;~NativeHandle(){if(value!=INVALID_HANDLE_VALUE)::CloseHandle(value);}};
        abc::FileContext files;
        NativeHandle reader{::CreateFileW((directory/"text.txt").c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr)};
        require(reader.value!=INVALID_HANDLE_VALUE,"Create independent shareable native reader");
        if(reader.value!=INVALID_HANDLE_VALUE) {
            abc::write_text_file(files,(directory/"text.txt").u16string(),u"updated",{});
            require(abc::read_text_file(files,(directory/"text.txt").u16string(),{})==u"updated","Native whole-file calls respect compatible external read sharing");
        }
    }
#endif
    {
        {std::ofstream out(directory/"text.txt",std::ios::binary);out << std::string(4096,'a');}
        abc::FileContext files;abc::ExecutionOptions options;std::size_t polls=0;
        options.cancelled=[&]{return ++polls>2;};files.execution_options=&options;
        error([&]{abc::read_text_file(files,(directory/"text.txt").u16string(),{3,4,5});},"E_CANCELLED");
        require(polls==3,"Whole-file decoding observes execution cancellation during native reads");
        files.execution_options=nullptr;
        require(abc::delete_file(files,(directory/"text.txt").u16string()),"Interrupted whole-file reading closes its native handle");
        {std::ofstream out(directory/"text.txt",std::ios::binary);out << std::string(4096,'a');}
        options={};options.instruction_limit=8;files.execution_options=&options;
        error([&]{abc::read_text_file(files,(directory/"text.txt").u16string(),{});},"E_LIMIT");
        files.execution_options=nullptr;
        require(abc::read_text_file(files,(directory/"text.txt").u16string(),{}).size()==4096,"Whole-file work-limit errors release the native reader for later calls");
    }
    const std::string unit_newline=
#ifdef _WIN32
        "\r\n";
#else
        "\n";
#endif
    result("uses Events,PointRect,FilesOperations; begin WriteStringToFile("+file+",'one'#13'two'#10'three'#13#10'four'); Write(ReadFileToEnd("+file+")); end.","one"+unit_newline+"two"+unit_newline+"three"+unit_newline+"four"+unit_newline);
    result("uses FilesOperations; begin FilesOperations.WriteStringToFile("+file+",'abc'); Write(FilesOperations.ReadFileToEnd("+file+")); end.","abc"+unit_newline);
    result("uses FilesOperations; begin WriteStringToFile("+file+",''); Writeln(ReadFileToEnd("+file+")=''); WriteStringToFile("+file+",#13#10); Write(ReadFileToEnd("+file+")); end.","True\n"+unit_newline);
    result("uses FilesOperations; begin DefaultEncoding:=Encoding.UTF8; var s:string:=nil; WriteStringToFile("+file+",s); Writeln(ReadAllText("+file+")); WriteStringToFile("+file+",'Я🌍'); Writeln(ReadAllText("+file+")); end.","nil\nЯ🌍\n");
    result("uses FilesOperations; function ReadFileToEnd(name:string):string; begin Result:='local'; end; begin WriteStringToFile("+file+",'native'); Writeln(ReadFileToEnd("+file+"),' ',Pos('native',FilesOperations.ReadFileToEnd("+file+"))=1); end.","local True\n");
    result("uses FilesOperations; type R=record ReadFileToEnd:string; end; begin var FilesOperations:R; FilesOperations.ReadFileToEnd:='field'; Writeln(FilesOperations.ReadFileToEnd); end.","field\n");
    result("uses FilesOperations; begin MkDir("+quote(directory/"unit-child")+"); ChDir("+quote(directory/"unit-child")+"); WriteStringToFile('relative.txt','local'); Writeln(ReadAllText('relative.txt')); end.","local\n");
    runtime_error("uses FilesOperations; begin Writeln(ReadFileToEnd("+quote(directory/"missing-unit.txt")+")); end.","E_IO");
    runtime_error("uses FilesOperations; begin WriteStringToFile(nil,'bad'); end.","E_IO");
    runtime_error("uses FilesOperations; begin Writeln(ReadFileToEnd(nil)); end.","E_IO");
    runtime_error("uses FilesOperations; begin DefaultEncoding:=Encoding.UTF8; WriteStringToFile("+file+",StringOfChar('Я',1048576)); end.","E_LIMIT");
    result("uses FilesOperations; begin WriteStringToFile("+file+",StringOfChar(#10,524288)); Writeln(Length(ReadFileToEnd("+file+"))); end.",std::to_string(524288*unit_newline.size())+"\n");
#ifdef _WIN32
    runtime_error("uses FilesOperations; begin WriteStringToFile("+file+",StringOfChar(#10,1048576)); ReadFileToEnd("+file+"); end.","E_LIMIT");
#else
    result("uses FilesOperations; begin WriteStringToFile("+file+",StringOfChar(#10,1048576)); Writeln(Length(ReadFileToEnd("+file+"))); end.","1048576\n");
#endif
    runtime_error("uses FilesOperations; begin WriteAllText("+file+",'x'); var files:=new Text[64]; for var i:=0 to 63 do files[i]:=OpenRead("+file+"); Writeln(ReadFileToEnd("+file+")); end.","E_LIMIT");
    result("uses FilesOperations; begin var name:="+quote(directory/fs::path(u8"Заметка 🌍.txt"))+"; WriteStringToFile(name,'Unicode'); Writeln(ReadAllText(name),' ',DeleteFile(name)); end.","Unicode True\n");
    try { (void)run("uses FilesOperations;\nbegin\nReadFileToEnd("+quote(directory/"absent-unit.txt")+");\nend."); require(false,"Expected FilesOperations IO diagnostic"); }
    catch (const abc::Error& caught) { require(caught.code=="E_IO" && caught.location.line==3 && !caught.russian.empty(),"FilesOperations retains call-site location and bilingual IO errors"); }
    result("begin Writeln(PABCSystem.Abs(-4),' ',PABCSystem.Chr(65)); end.","4 A\n");
    for (const auto* source:{"begin Writeln(ReadFileToEnd('x')); end.","begin WriteStringToFile('x','y'); end.",
        "begin Writeln(FilesOperations.ReadFileToEnd('x')); end.","uses Events; begin Writeln(Events.Abs(1)); end.",
        "uses FilesOperations; begin Writeln(FilesOperations.Abs(1)); end."}) compile_error(source,"E_NAME");
    for (const auto* source:{"uses FilesOperations; begin Writeln(ReadFileToEnd(1)); end.",
        "uses FilesOperations; begin WriteStringToFile('x',1); end.","uses FilesOperations; begin FilesOperations.WriteStringToFile('x'); end."}) compile_error(source,"E_TYPE");
    {
        std::istringstream input; std::ostringstream output;
        error([&]{abc::execute(abc::compile("begin Writeln('must not run'); WriteStringToFile('x','y'); end."),input,output);},"E_NAME");
        require(output.str().empty(),"Unit imports are checked before execution");
    }
    result("begin DefaultEncoding:=Encoding.UTF8; var f:=OpenWrite("+file+"); f.Write(' ',#13,#10,'Я','🌍'); f.Close; f.Reset; Writeln(Ord(ReadChar(f)),' ',Ord(f.ReadChar),' ',Ord(f.ReadChar),' ',f.ReadChar); Writeln(Ord(f.ReadChar),' ',Ord(f.ReadChar),' ',Ord(f.ReadChar),' ',f.Eof); f.Close; end.","32 13 10 Я\n55356 57101 65535 True\n");
    result("begin var f:=OpenWrite("+file+"); f.Writeln('ax'); f.Writeln('by'); f.Close; f.Reset; Writeln(ReadlnChar(f),' ',f.ReadlnChar,' ',f.Eof); f.Close; end.","a b True\n");
    result("begin var f:=OpenWrite("+file+"); f.Write('Яx 65535'); f.Close; f.Reset; var c:char; var w:word; Read(f,c); Writeln(c); Read(f,c); Read(f,w); Writeln(c,' ',w); f.Close; end.","Я\nx 65535\n");
    result("begin DefaultEncoding:=Encoding.UTF8; var f:=OpenWrite("+file+"); f.Write(#55356,#57101); f.Close; Writeln(ReadAllText("+file+")); end.","🌍\n");
    result("begin var f:=OpenWrite("+file+"); f.Writeln(byte(255),' ',shortint(-128),' ',smallint(-32768)); f.Close; f.Reset; var b:byte; var s:shortint; var n:smallint; Read(f,b,s,n); Writeln(b,' ',s,' ',n); f.Close; end.","255 -128 -32768\n");
    runtime_error("begin WriteAllText("+file+",'256'); var f:=OpenRead("+file+"); var b:byte; Read(f,b); end.","E_OVERFLOW");
    runtime_error("begin WriteAllText("+file+",'-129'); var f:=OpenRead("+file+"); var s:shortint; Read(f,s); end.","E_OVERFLOW");
    runtime_error("begin WriteAllText("+file+",'32768'); var f:=OpenRead("+file+"); var n:smallint; Read(f,n); end.","E_OVERFLOW");
    result("begin var f:=OpenWrite("+file+"); f.Writeln(MaxLongWord,' ',MaxUInt64); f.Close; f.Reset; var w:longword; var u:uint64; Read(f,w,u); Writeln(w,' ',u); f.Close; end.","4294967295 18446744073709551615\n");
    runtime_error("begin WriteAllText("+file+",'18446744073709551616'); var f:=OpenRead("+file+"); var u:uint64; Read(f,u); end.","E_OVERFLOW");
    runtime_error("begin WriteAllText("+file+",'-1'); var f:=OpenRead("+file+"); var u:uint64; Read(f,u); end.","E_OVERFLOW");
    runtime_error("begin WriteAllText("+file+",'4294967296'); var f:=OpenRead("+file+"); var w:longword; Read(f,w); end.","E_OVERFLOW");
    result("begin var f:Text; Assign(f,"+file+"); Rewrite(f); Writeln(f,12,' ',34,' tail'); Close(f); Reset(f); var a,b:integer; var s:string; Read(f,a,b); Read(f,s); Writeln(a,' ',b,' [',s,'] ',Eoln(f),' ',Eof(f)); Readln(f,s); Writeln('[',s,'] ',Eof(f)); Readln(f,s); Writeln('[',s,']'); Close(f); end.","12 34 [ tail] True False\n[] True\n[]\n");
    result("procedure Add(f:Text); begin Writeln(f,'добавлено 🌍'); end; begin DefaultEncoding:=Encoding.UTF8; var f:=OpenAppend("+file+"); var alias:=f; Add(alias); Close(alias); var g:=OpenRead("+file+"); Readln(g); Writeln(ReadString(g)); Close(g); end.","добавлено 🌍\n");
    result("begin var f:=new TextFile; Rewrite(f,"+file+"); Write(f,'abc'); Rewrite(f); Write(f,'X'); Close(f); Writeln(ReadAllText("+file+")); Rewrite(f); Write(f,'abcdef'); Flush(f); Rewrite(f); Write(f,'XY'); Close(f); Writeln(ReadAllText("+file+")); end.","abcX\nXYcdef\n");
    result("begin var f:Text; Write(f); Read(f); Flush(f); AssignFile(f,"+file+"); Rewrite(f); Writeln(f,1,' ',2147483648,' ',1.5,' ',True,' word'); CloseFile(f); Reset(f); Writeln(ReadInteger(f),' ',ReadInt64(f),' ',ReadReal(f),' ',ReadBoolean(f),' ',ReadLexem(f)); Writeln(SeekEoln(f)); Readln(f); Writeln(SeekEof(f)); Close(f); end.","1 2147483648 1.5 True word\nTrue\nTrue\n");
    result("begin var f:=OpenWrite("+file+"); Writeln(f,'a'); Writeln(f,'b'); Close(f); Reset(f); var s,t:string; Readln(f,s,t); Writeln('[',s,'] [',t,']'); Writeln(ReadlnString(f)); Close(f); end.","[a] []\nb\n");
    result("type Holder=record f:Text; end; begin var h:Holder; var a:=new Text[2]; Assign(h.f,"+file+"); Rewrite(h.f); Writeln(h.f,'record'); Close(h.f); Assign(a[1],"+other+"); Rewrite(a[1]); Writeln(a[1],'array'); Close(a[1]); Writeln(ReadAllLines("+file+")[0],' ',ReadAllLines("+other+")[0]); end.","record array\n");
    result("function Make:Text; begin Rewrite(Result,"+file+"); end; begin var f:=Make; Writeln(f,'result'); Close(f); Writeln(ReadAllLines("+file+")[0]); end.","result\n");
    result("begin var f:Text; Assign(f,"+file+"); MkDir("+quote(directory/"child")+"); ChDir("+quote(directory/"child")+"); Rewrite(f); Writeln(f,'bound'); Close(f); Writeln(ReadAllLines("+file+")[0],' ',FileExists('text.txt')); end.","bound False\n");
    result("begin var f:=OpenWrite("+file+"); Writeln(f,'automatic close'); end.","");
    result("begin Writeln(ReadAllLines("+file+")[0]); end.","automatic close\n");
    const auto path=directory/"text.txt";
    { std::ofstream out(path,std::ios::binary); out << "\xef\xbb\xbf" "first\rsecond\r\nthird\n"; }
    result("begin var f:=OpenRead("+file+"); while not Eof(f) do Writeln('[',ReadString(f),']'); Close(f); end.","[first]\n[second]\n[third]\n");
    { std::ofstream out(path,std::ios::binary); out << "  \t\r\n42  \t\n"; }
    result("begin var f:=OpenRead("+file+"); Writeln(SeekEoln(f),' ',Eof(f)); Readln(f); Writeln(ReadlnInteger(f),' ',Eof(f)); Close(f); end.","True False\n42 True\n");
    { std::ofstream out(path,std::ios::binary); out << "\xe3\x80\x80" "42 9223372036854775807 -1.5e2 FALSE"; }
    result("begin var f:=OpenRead("+file+",Encoding.UTF8); var n:integer; var big:int64; var r:real; var b:boolean; Read(f,n,big,r,b); Writeln(n,' ',big,' ',r,' ',b); Close(f); end.","42 9223372036854775807 -150 False\n");
    { std::ofstream out(path,std::ios::binary); out.write("42\0\0\n",5); }
    result("begin var f:=OpenRead("+file+"); Writeln(ReadInteger(f)); Close(f); end.","42\n");
    { std::ofstream out(path,std::ios::binary); out << "2147483648"; }
    runtime_error("begin var f:=OpenRead("+file+"); var n:integer; Read(f,n); end.","E_OVERFLOW");
    { std::ofstream out(path,std::ios::binary); out << "999999999999999999999999x"; }
    runtime_error("begin var f:=OpenRead("+file+"); ReadInteger(f); end.","E_FORMAT");
    { std::ofstream out(path,std::ios::binary); out << "maybe"; }
    runtime_error("begin var f:=OpenRead("+file+"); var b:boolean; Readln(f,b); end.","E_FORMAT");
    { std::ofstream out(path,std::ios::binary); }
    runtime_error("begin var f:=OpenRead("+file+"); ReadInteger(f); end.","E_EOF");
    runtime_error("begin var f:Text; Reset(f); end.","E_IO");
    runtime_error("begin var f:Text; Writeln(f,1); end.","E_IO");
    runtime_error("begin var f:Text; Close(f); end.","E_IO");
    runtime_error("begin var f:=OpenWrite("+file+"); Writeln(f,1); Close(f); Close(f); end.","E_IO");
    runtime_error("begin var f:=OpenWrite("+file+"); Eof(f); end.","E_IO");
    runtime_error("begin var f:=OpenWrite("+file+"); var n:integer; Read(f,n); end.","E_IO");
    runtime_error("begin var f:=OpenRead("+file+"); Writeln(f,'bad'); end.","E_IO");
    { std::ofstream out(path,std::ios::binary); out << "\xff"; }
    result("begin var f:=OpenRead("+file+");Writeln(f.ReadToEnd);f.Close;end.","я\n");
    { std::ofstream out(path,std::ios::binary); out << std::string(1'048'577,'x'); }
    runtime_error("begin var f:=OpenRead("+file+"); f.ReadToEnd; end.","E_LIMIT");
    runtime_error("begin var f:=OpenAppend("+file+"); end.","E_LIMIT");
    runtime_error("begin var f:=OpenWrite("+file+"); var s:string:='x'; var i:=0; while i<20 do begin s:=s+s; Inc(i); end; Write(f,s); Writeln(f); end.","E_LIMIT");
    result("begin var f:=OpenWrite("+file+"); var s:string:='a'; var i:=0; while i<11 do begin s:=s+s; Inc(i); end; Write(f,s); Flush(f); Close(f); Writeln(Length(ReadAllText("+file+"))); end.","2048\n");
    result("begin DefaultEncoding:=Encoding.UTF8; var f:=OpenWrite("+file+"); Write(f,Copy('🌍',1,1)); Write(f,Copy('🌍',2,1)); Close(f); Writeln(ReadAllText("+file+")); end.","🌍\n");
    runtime_error("begin var files:=new List<Text>; var i:=0; while i<65 do begin files.Add(OpenRead("+file+")); Inc(i); end; end.","E_LIMIT");
    result("begin var files:=new List<Text>; var i:=0; while i<200 do begin var f:=OpenRead("+file+"); Close(f); files.Add(f); Inc(i); end; Writeln(files.Count); end.","200\n");
    runtime_error("uses Collections; begin var m:=new AssocArray<string,Text>; Reset(m['absent']); end.","E_NIL");
    for (auto source:{"begin var f:Text; var n:integer:=f; end.",
         "begin var f:Text; var n:integer; Read(f,1); end.",
         "begin var f:Text; Writeln(1,f); end.","begin var f:Text; Readln(1); end.",
         "begin var f:Text; Reset(f,1); end.",
         "begin var f:=new Text(1); end.","begin var f:Text; Read(f,f); end."}) compile_error(source,"E_TYPE");
    compile_error("uses Collections; begin var s:=new Stack<Text>; Writeln(s.ToString); end.","E_UNSUPPORTED");
    error([&]{ (void)run("begin var f:=OpenWrite("+other+"); Writeln(f,'must not run'); var n:integer:='bad'; end."); },"E_TYPE");
    result("begin Writeln(ReadAllLines("+other+")[0]); end.","array\n");
    auto program=abc::compile("begin var f:Text; Rewrite(f,'x'); Writeln(f,1); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::file_output) { instruction.type=abc::Type::integer; break; }
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin var f:Text; var n:integer; Readln(f,n); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::file_read) { instruction.type=abc::Type::real; break; }
    error([&]{abc::verify(program);},"E_BYTECODE");
    try { (void)run("begin\n var f:Text;\n Writeln(f,1);\nend."); require(false,"Expected file error"); }
    catch (const abc::Error& caught) {
        require(caught.code=="E_IO" && caught.location.line==3 && !caught.russian.empty(),"Text file error retains source line and both languages");
    }
    result("begin var f:Text; f.Write; f.Print(); f.Flush; end.","");
    result("begin var f:=OpenWrite("+file+"); f.Write(1,' ',2); f.Writeln; f.Print(3,4); f.Println('a','b'); f.Println(); f.Writeln('last'); f.Flush(); f.Close; f.Reset(); Writeln('[',f.ReadString,']'); Writeln('[',f.ReadlnString(),']'); Writeln('[',f.ReadlnString,']'); Writeln('[',f.ReadString(),'] ',f.Eof()); f.Close(); end.","[1 2]\n[3 4 a b]\n[]\n[last] True\n");
    result("begin DefaultEncoding:=Encoding.UTF8; var f:=OpenWrite("+file+"); f.Writeln(' 42 rest'); f.Writeln('1.5'); f.Writeln('TRUE'); f.Writeln('word tail'); f.Close; f.Reset; Writeln(f.ReadInteger,' [',f.ReadString,']'); Writeln(f.ReadlnReal(),' ',f.ReadlnBoolean); Writeln(f.ReadWord); Writeln('[',f.ReadlnString,'] ',f.SeekEof); f.Close; f.Append; f.Println('добавлено','🌍'); f.Close; f.Reset; f.Readln; f.Readln(); f.Readln; f.Readln; Writeln(f.ReadString); f.Close; end.","42 [ rest]\n1.5 True\nword\n[ tail] True\nдобавлено 🌍\n");
    result("begin var expected:=ExpandFileName("+quote(directory/"missing.txt")+");var f:Text; Assign(f,"+quote(directory/"missing.txt")+"); Writeln(f.Name,' ',f.FullName()=expected); ChDir("+quote(directory/"child")+"); Writeln(f.FullName=expected); end.","missing.txt True\nTrue\n");
    { std::ofstream out(path,std::ios::binary); out << "12 rest\r\nnext\rtail\n"; }
    result("begin var f:=OpenRead("+file+"); Writeln(f.ReadInteger); Writeln('[',f.ReadToEnd(),']'); Writeln(f.Eof,' [',f.ReadToEnd,']'); f.Close; Writeln(f.Name); end.","12\n[ rest\r\nnext\rtail\n]\nTrue []\ntext.txt\n");
    result("begin var f:=OpenRead("+file+"); Writeln(f.ReadlnInteger,' ',f.Eoln); f.Readln; Writeln(f.ReadlnString,' ',f.SeekEoln()); f.Close; end.","12 False\ntail True\n");
    result("var calls:integer; var f:Text; function GetFile:Text; begin Inc(calls); Result:=f; end; function Change:integer; begin Write(f,'pre'); Result:=2; end; begin f:=OpenWrite("+file+"); GetFile().Print(1,Change); f.Close; Writeln(ReadAllText("+file+"),' ',calls); end.","pre1 2  1\n");
    result("var f,g:Text; function Change:integer; begin f:=g; Result:=2; end; begin f:=OpenWrite("+file+"); g:=OpenWrite("+other+"); var saved:=f; f.Println(1,Change); saved.Close; g.Close; Writeln(ReadAllLines("+file+")[0],' [',ReadAllText("+other+"),']'); end.","1 2 []\n");
    result("type Holder=record f:Text; end; begin var h:Holder; h.f:=OpenRead("+file+"); var a:=new Text[1]; a[0]:=h.f; Writeln(a[0].ReadInteger,' ',h.f.ReadlnInteger); a[0].Close; end.","1 2\n");
    result("begin var f:=OpenWrite("+file+"); var s:string:=nil; f.Write(1,2,3,4,5,6,7,8,9,0,1,2,3,4,5,6); f.Print(s,'',true,1.5); f.Close; Writeln(ReadAllText("+file+")); end.","1234567890123456nil  True 1.5 \n");
    runtime_error("begin var f:Text; f.Writeln(Arr(1)); end.","E_IO");
    for (const auto* source:{"begin var f:Text; f.Print(f); end.",
        "begin var f:Text; var n:integer:=f.Write(1); end.","begin var f:Text; f.Readln(1); end.",
        "begin var f:Text; f.Reset('x'); end.","begin var f:Text; f.Name:='bad'; end.",
        "begin var f:Text; Writeln(f.FullName(1)); end.","begin var f:Text; f.ReadWord(1); end.",
        "begin var f:Text; f.Eof:=true; end."}) compile_error(source,"E_TYPE");
    for (const auto* method:{"ReadInt64","Missing"})
        compile_error(std::string("begin var f:Text; f.")+method+"; end.","E_NAME");
    runtime_error("begin var f:Text; Writeln(f.Name); end.","E_NIL");
    runtime_error("begin var f:Text; Writeln(f.FullName); end.","E_NIL");
    runtime_error("begin var f:Text; Writeln(f.ReadToEnd); end.","E_NIL");
    runtime_error("begin var f:=OpenWrite("+file+"); Writeln(f.ReadToEnd); end.","E_NIL");
    runtime_error("begin var f:=OpenRead("+file+"); f.Close; Writeln(f.ReadToEnd); end.","E_NIL");
    runtime_error("begin var f:=OpenRead("+file+"); f.Println(1); end.","E_IO");
    runtime_error("begin var f:Text; f.Writeln; end.","E_IO");
    runtime_error("uses Collections; begin var m:=new AssocArray<string,Text>; m['missing'].Close; end.","E_NIL");
    runtime_error("uses Collections; begin var m:=new AssocArray<string,Text>; m['missing'].Write; end.","E_NIL");
    runtime_error("begin var f:=OpenWrite("+file+"); var s:string:='x'; var i:=0; while i<20 do begin s:=s+s; Inc(i); end; f.Print(s); end.","E_LIMIT");
    result("begin var f:=OpenWrite("+other+"); f.Write('preserved'); f.Close; end.","");
    compile_error("begin var f:=OpenWrite("+other+"); f.Writeln('must not run'); f.ReadInteger(1); end.","E_TYPE");
    result("begin Writeln(ReadAllText("+other+")); end.","preserved\n");
    program=abc::compile("begin var f:Text; f.Println(1); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::file_output) instruction.operand=68;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin var f:Text; f.Print(1); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::file_output) instruction.type=abc::Type::integer;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin var f:Text; f.Print(1); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::file_output) instruction.operand=10;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin var f:Text; f.Print(1); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::push) { instruction.op=abc::Op::make_default; instruction.type=abc::Type::text_file; instruction.operand=0; }
    error([&]{abc::verify(program);},"E_BYTECODE");
    try { (void)run("begin\n var f:Text;\n Writeln(f.ReadToEnd);\nend."); require(false,"Expected Text method error"); }
    catch (const abc::Error& caught) {
        require(caught.code=="E_NIL" && caught.location.line==3 && caught.russian=="Нельзя обратиться к пустой ссылке nil",
            "Text member error retains both languages and source line");
    }
}

void text_file_changes() {
    namespace fs=std::filesystem;
    const auto root=fs::temp_directory_path();
    const auto directory=root/fs::path("ABC text changes "+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!fs::create_directory(directory)) throw std::runtime_error("Cannot create file-change test directory");
    struct Cleanup {
        fs::path path,root;
        ~Cleanup() {
            std::error_code error;
            const auto target=fs::weakly_canonical(path,error), parent=fs::weakly_canonical(root,error);
            if (!error && target.parent_path()==parent && target.filename().generic_u8string().starts_with(u8"ABC text changes ")) fs::remove_all(target,error);
        }
    } cleanup{directory,root};
    auto quote=[](const fs::path& path) {
        const auto bytes=path.generic_u8string(); std::string result="'";
        for (auto c:bytes) { result+=static_cast<char>(c); if (c==u8'\'') result+='\''; }
        return result+"'";
    };
    const auto source=directory/"source.txt", destination=directory/"destination.txt";
    const auto from=quote(source), to=quote(destination), folder=quote(directory);
    const auto prefix="begin WriteAllText("+from+",'source'); var f:Text; Assign(f,"+from+"); ";
    result(prefix+"Rename(f,"+to+"); Writeln(FileExists("+from+"),' ',FileExists("+to+"),' ',f.Name); f.Erase; Writeln(ReadAllText("+to+")); Assign(f,"+to+"); Erase(f); f.Erase(); Writeln(FileExists("+to+"),' ',f.Name); end.","False True source.txt\nsource\nFalse destination.txt\n");
    result(prefix+"f.Rename("+from+"); Writeln(ReadAllText("+from+")); f.Erase; end.","source\n");
    result("procedure MoveFile(f:Text; name:string); begin f.Rename(name); end; begin WriteAllText("+from+",'routines'); var f:Text; Assign(f,"+from+"); var alias:=f; MoveFile(alias,"+to+"); Writeln(f.Name,' ',alias.Name,' ',ReadAllText("+to+")); Assign(alias,"+to+"); f.Erase; end.","source.txt source.txt routines\n");
    result("var calls:integer; var f:Text; function GetFile:Text; begin Inc(calls); Result:=f; end; begin WriteAllText("+from+",'once'); Assign(f,"+from+"); GetFile().Rename("+to+"); Writeln(calls,' ',ReadAllText("+to+")); Assign(f,"+to+"); f.Erase; end.","1 once\n");
    fs::create_directory(directory/"child");
    result(prefix+"ChDir("+quote(directory/"child")+"); f.Rename('relative.txt'); Writeln(FileExists('relative.txt'),' ',FileExists("+from+"),' ',f.Name); Assign(f,'relative.txt'); f.Erase; end.","True False source.txt\n");
    for (const auto* operation:{"Erase(f)","f.Erase","Rename(f,'new.txt')","f.Rename('new.txt')"})
        runtime_error(std::string("begin var f:Text; ")+operation+"; end.","E_IO");
    runtime_error("uses Collections; begin var m:=new AssocArray<string,Text>; Erase(m['missing']); end.","E_NIL");
    runtime_error("uses Collections; begin var m:=new AssocArray<string,Text>; m['missing'].Rename('new.txt'); end.","E_NIL");
    runtime_error("begin var f:Text; Assign(f,"+from+"); f.Rename("+to+"); end.","E_IO");
    runtime_error(prefix+"WriteAllText("+to+",'occupied'); f.Rename("+to+"); end.","E_IO");
    result("begin Writeln(ReadAllText("+from+"),' ',ReadAllText("+to+")); end.","source occupied\n");
    for (const auto& target:{std::string("nil"),std::string("''"),folder,quote(directory/"absent"/"file.txt")})
        runtime_error(prefix+"Rename(f,"+target+"); end.","E_IO");
    runtime_error(prefix+"var bad:string:=#0; f.Rename(bad); end.","E_IO");
#ifdef _WIN32
    runtime_error(prefix+"ChDir("+folder+"); var spaced:string; SetLength(spaced,1); f.Rename(spaced); end.","E_IO");
#else
    result(prefix+"ChDir("+folder+"); var spaced:string; SetLength(spaced,1); f.Rename(spaced); Assign(f,spaced); Writeln(f.Name=' ',' ',ReadAllText(spaced)); f.Erase; end.","True source\n");
#endif
    runtime_error("begin var f:Text; Assign(f,"+folder+"); f.Erase; end.","E_IO");
    runtime_error("begin var f:Text; Assign(f,"+folder+"); f.Rename("+quote(directory/"folder-copy")+"); end.","E_IO");
    require(fs::is_directory(directory/"child"),"Erase and Rename never remove directories");
    { std::ofstream out(source,std::ios::binary); out << std::string(1'048'577,'\xff'); }
    result("begin DeleteFile("+to+"); var f:Text; Assign(f,"+from+"); f.Rename("+to+"); Writeln(FileExists("+from+"),' ',FileExists("+to+")); end.","False True\n");
    { std::ifstream input(destination,std::ios::binary); const std::string bytes((std::istreambuf_iterator<char>(input)),{});
      require(bytes==std::string(1'048'577,'\xff'),"Text Rename preserves binary files beyond the text IO limit"); }
    result("begin var f:Text; Assign(f,"+to+"); f.Erase; end.","");
    runtime_error(prefix+"f.Rename("+to+"); f.Reset; end.","E_IO");
    result("begin Writeln(ReadAllText("+to+")); DeleteFile("+to+"); end.","source\n");
    result(prefix+"var reader:=OpenRead("+from+"); Assign(reader,"+to+"); WriteAllText("+to+",'other'); reader.Erase; Writeln(FileExists("+from+"),' ',FileExists("+to+"),' ',reader.ReadToEnd); reader.Close; f.Erase; end.","True False source\n");
#ifdef _WIN32
    runtime_error(prefix+"var reader:=OpenRead("+from+"); f.Erase; end.","E_IO");
    runtime_error(prefix+"var reader:=OpenRead("+from+"); f.Rename("+to+"); end.","E_IO");
    result(prefix+"var reader:=OpenRead("+from+"); Writeln(DeleteFile("+from+"),' ',RenameFile("+from+","+to+")); reader.Close; f.Erase; end.","False False\n");
    runtime_error(prefix+"var reader:=OpenRead("+from+"); Assign(reader,"+to+"); f.Erase; end.","E_IO");
    result("begin var f:=OpenWrite("+from+"); WriteAllText("+to+",'other'); Assign(f,"+to+"); f.Rewrite; Writeln(DeleteFile("+from+"),' ',DeleteFile("+to+")); f.Close; Writeln(DeleteFile("+from+")); end.","False True\nTrue\n");
    result(prefix+"var reader:=OpenRead("+from+"); Writeln(RenameFile("+from+","+from+")); reader.Close; f.Erase; end.","True\n");
    result("begin WriteAllText("+quote(directory/"child"/"held.txt")+",'held'); var reader:=OpenRead("+quote(directory/"child"/"held.txt")+"); Writeln(RenameDirectory("+quote(directory/"child")+","+quote(directory/"moved-child")+")); reader.Close; Writeln(RenameDirectory("+quote(directory/"child")+","+quote(directory/"moved-child")+")); Writeln(RenameDirectory("+quote(directory/"moved-child")+","+quote(directory/"child")+")); end.","False\nTrue\nTrue\n");
    { std::ofstream out(source); out << "read only"; }
    require(::SetFileAttributesW(source.c_str(),FILE_ATTRIBUTE_READONLY)!=0,"Prepare readonly erase test");
    runtime_error("begin var f:Text; Assign(f,"+from+"); f.Erase; end.","E_IO");
    require(::SetFileAttributesW(source.c_str(),FILE_ATTRIBUTE_NORMAL)!=0,"Restore readonly test file");
#else
    result(prefix+"var reader:=OpenRead("+from+"); f.Erase; Writeln(FileExists("+from+"),' ',reader.ReadToEnd); reader.Close; end.","False source\n");
    result(prefix+"var reader:=OpenRead("+from+"); f.Rename("+to+"); Writeln(FileExists("+from+"),' ',ReadAllText("+to+"),' ',reader.ReadToEnd); reader.Close; Assign(f,"+to+"); f.Erase; end.","False source source\n");
    std::error_code link_error;
    fs::create_symlink(directory/"missing-target",directory/"dangling",link_error);
    if (!link_error) {
        result("begin var f:Text; Assign(f,"+quote(directory/"dangling")+"); f.Erase; end.","");
        require(!fs::is_symlink(fs::symlink_status(directory/"dangling")),"Erase removes dangling links without touching targets");
    }
#endif
    result("begin var f:Text; Assign(f,"+from+"); f.Erase; f.Erase; end.","");
    for (const auto* program:{"begin Erase('x'); end.","begin var f:Text; Erase(f,1); end.",
        "begin var f:Text; Rename(f,1); end.","begin var f:Text; f.Erase(1); end.",
        "begin var f:Text; f.Rename; end.","begin var f:Text; f.Rename('a','b'); end.",
        "begin var f:Text; var n:integer:=f.Erase; end."}) compile_error(program,"E_TYPE");
    result("begin WriteAllText("+from+",'preserved'); end.","");
    error([&]{(void)run("begin var f:Text; Assign(f,"+from+"); f.Erase; f.Rename(1); end.");},"E_TYPE");
    result("begin Writeln(ReadAllText("+from+")); DeleteFile("+from+"); end.","preserved\n");
    auto program=abc::compile("begin var f:Text; Rename(f,'x'); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::push) { instruction.type=abc::Type::integer; program.constants[instruction.operand]=std::int32_t{1}; }
    error([&]{abc::verify(program);},"E_BYTECODE");
    for (const auto* operation:{"f.Erase","f.Rename('new.txt')"}) {
        try { (void)run("begin\n var f:Text; Assign(f,"+folder+");\n "+operation+";\nend."); require(false,"Expected file-change error"); }
        catch (const abc::Error& caught) {
            require(caught.code=="E_IO" && caught.location.line==3 && !caught.russian.empty()
                && std::string(caught.what()).starts_with("Cannot "),"Erase and Rename report both languages and source line");
        }
    }
}

void endpoint_collections() {
    result("uses Collections; begin var s:=new Stack<integer>; writeln(s.IsEmpty); s.Push(1); s.Push(2); writeln(s.Top,' ',s.Top(),' ',s.Pop(),' ',s.Pop,' ',s.IsEmpty()); s.Push(3); writeln(s.Pop); end.", "True\n2 2 2 1 True\n3\n");
    result("uses Collections; begin var q:=new Queue<string>(); writeln(q.IsEmpty()); q.Enqueue('first'); q.Enqueue('second'); writeln(q.Top,' ',q.Top(),' ',q.Dequeue,' ',q.Dequeue(),' ',q.IsEmpty); q.Enqueue('again'); writeln(q.Top); end.", "True\nfirst first first second True\nagain\n");
    result("uses Collections; type S=Stack<int64>; begin var s:=new S; s.Push(2147483648); s.Push(1); writeln(s.Pop,' ',s.Pop); end.", "1 2147483648\n");
    result("uses Collections; begin var s:=new Stack<integer>; var alias:=s; alias.Push(7); writeln(s=alias,' ',s.Pop); end.", "True 7\n");
    result("uses Collections; type P=record x:integer; end; begin var p:P; p.x:=3; var s:=new Stack<P>; s.Push(p); p.x:=9; var top:=s.Top; top.x:=8; var removed:=s.Pop; writeln(removed.x,' ',p.x,' ',s.IsEmpty); end.", "3 9 True\n");
    result("uses Collections; begin var a:=Arr(1); var q:=new Queue<array of integer>; q.Enqueue(a); a[0]:=7; var b:=q.Dequeue; writeln(b[0]); end.", "7\n");
    result("uses Collections; procedure Add(s:Stack<integer>); begin s.Push(4); end; procedure Replace(var s:Stack<integer>); begin s:=new Stack<integer>; s.Push(9); end; begin var s:=new Stack<integer>; Add(s); var alias:=s; Replace(s); writeln(s.Pop,' ',alias.Pop); end.", "9 4\n");
    result("uses Collections; begin var s:Stack<integer>; var q:Queue<string>; writeln(s=nil,' ',q=nil); s:=new Stack<integer>; q:=new Queue<string>; writeln(s=nil,' ',q=nil); end.", "True True\nFalse False\n");
    result("uses Collections; begin var s:=new Stack<integer>; var q:=new Queue<Stack<integer>>; s.Push(8); q.Enqueue(s); var popped:=q.Dequeue; writeln(popped.Pop,' ',s.IsEmpty); end.", "8 True\n");
    result("uses Collections; begin var s:=new Stack<integer>; writeln('[',s.ToString,']'); s.Push(1); s.Push(2); writeln('[',s.ToString(),']'); s.Print; s.Println(); var q:=new Queue<integer>; q.Enqueue(1); q.Enqueue(2); writeln('[',q.ToString,']'); q.Print; write('|'); q.Println; end.", "[]\n[2 1 ]\n2 1 \n2 1 \n[1 2 ]\n1 2 |1 2 \n");
    result("uses Collections; begin var q:=new Queue<string>; q.Enqueue('Привет 🌍'); q.Enqueue('nil'); writeln(q.ToString); var s:=new Stack<boolean>; s.Push(true); s.Push(false); writeln(s.ToString); end.", "Привет 🌍 nil \nFalse True \n");
    result("uses Collections; begin var q:=new Queue<integer>; var i:=0; var sum:=0; while i<50000 do begin q.Enqueue(i); sum:=sum+q.Dequeue; Inc(i); end; writeln(sum,' ',q.IsEmpty); end.", "1249975000 True\n");
    result("uses Collections; function Make:Queue<integer>; begin Result:=new Queue<integer>; Result.Enqueue(6); end; begin var a:=new Queue<integer>[2]; a[0]:=Make; writeln(a[0].Dequeue,' ',a[1]=nil); end.", "6 True\n");
    for (const auto* text : {
        "uses Collections; begin var s:=new Stack<integer>; s.Pop; end.",
        "uses Collections; begin var s:=new Stack<integer>; writeln(s.Top); end.",
        "uses Collections; begin var q:=new Queue<integer>; q.Dequeue; end.",
        "uses Collections; begin var q:=new Queue<integer>; writeln(q.Top); end."}) runtime_error(text,"E_EMPTY");
    runtime_error("uses Collections; begin var s:Stack<integer>; s.Push(1); end.","E_NIL");
    runtime_error("uses Collections; begin var q:Queue<integer>; writeln(q.IsEmpty); end.","E_NIL");
    compile_error("begin var s:=new Stack<integer>; end.","E_UNSUPPORTED");
    compile_error("uses Collections; begin var q:=new Queue<integer>; q.Enqueue('bad'); end.","E_TYPE");
    compile_error("uses Collections; begin var s:=new Stack<integer>; s.Push; end.","E_TYPE");
    compile_error("uses Collections; begin var q:=new Queue<integer>; q.Dequeue(1); end.","E_TYPE");
    compile_error("uses Collections; begin var q:=new Queue<integer>; q.Push(1); end.","E_NAME");
    compile_error("uses Collections; begin var s:=new Stack<integer>; s.Enqueue(1); end.","E_NAME");
    compile_error("uses Collections; begin var s:=new Stack<integer>; writeln(s[0]); end.","E_TYPE");
    compile_error("uses Collections; begin var q:=new Queue<integer>; writeln(Length(q)); end.","E_TYPE");
    compile_error("uses Collections; begin var s:=new Stack<integer>; Sort(s); end.","E_TYPE");
    compile_error("uses Collections; begin var q:=new Queue<integer>; writeln(q.Count); end.","E_NAME");
    result("program EndpointRecordPrint;uses Collections;type P=record x:integer;end;begin var s:=new Stack<P>;var item:P;s.Push(item);s.Print;end.","EndpointRecordPrint.P \n");
    compile_error("uses Collections; begin var q:=new Queue<integer>; var s:=new Stack<integer>; q:=s; end.","E_TYPE");
    for (const auto* name : {"Stack", "Queue"}) {
        try {
            (void)run(std::string("uses Collections; begin\n var c:=new ")+name+"<integer>;\n c.Top; end.");
            require(false,"Expected bilingual empty-collection error");
        } catch (const abc::Error& caught) {
            require(caught.code=="E_EMPTY" && caught.location.line==3
                && std::string(caught.what())==std::string(name)+" is empty"
                && caught.russian==(std::string(name)=="Stack" ? "Стек пуст" : "Очередь пуста"),"Empty collection retains source line and both languages");
        }
    }
    auto program=abc::compile("uses Collections; begin var s:=new Stack<integer>; s.Push(1); writeln(s.Pop); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::endpoint_call) instruction.operand=999;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("uses Collections; begin var q:=new Queue<integer>; writeln(q.IsEmpty); end.");
    program.types[0].kind=abc::CompoundKind::array;
    error([&]{abc::verify(program);},"E_BYTECODE");
    abc::ExecutionOptions limits; limits.allocation_limit=5;
    error([&]{(void)run("uses Collections; begin var q:=new Queue<integer>; var i:=0; while i<10 do begin q.Enqueue(i); q.Dequeue; Inc(i); end; end.","",limits);},"E_LIMIT");
}

void buffer_collections() {
    result("uses Collections; begin var d:=new DynArray<integer>; writeln(d.Count,' ',d.Capacity,' ',MIN_CAP,' ',INC_CAP_FACTOR); d.Add(7); d.Add(2); d.Insert(1,9); writeln(d[0],d.Elem[1],d[2],' ',d.Count,' ',d.Find(9),' ',d.Find(3)); d.Remove(1); writeln(d.ToString); end.","0 4 4 2\n792 3 1 -1\n7 2 \n");
    result("uses Collections; begin var d:=new DynArray<integer>(3); writeln(d.Count,' ',d.Capacity,' ',d[0]); d[0]:=1; d.Elem[1]:=2; d[2]:=3; d.Resize(1); d.Count:=3; writeln(d.ToString); d.Capacity:=12; d.Capacity:=2; d.Reserve(-1); writeln(d.Capacity); d.Resize(13); writeln(d.Count,' ',d.Capacity,' ',d[2],' ',d[12]); end.","3 10 0\n1 2 3 \n12\n13 26 3 0\n");
    result("uses Collections; begin var d:=new DynArray<integer>(3); d[2]:=9; d.Resize(1); d.Reserve(20); d.Resize(21); writeln(d[2],' ',d.Capacity); end.","0 42\n");
    result("uses Collections; begin var d:=new DynArray<integer>; d.Add(1); d.Add(2); d.Add(3); d.Remove(1); d.Resize(3); writeln(d.ToString); end.","1 3 3 \n");
    result("uses Collections; type D=DynArray<string>; begin var d:=new D(1); d[0]:='Привет'; var alias:=d; alias.Add('мир'); alias.Elem[0]:='Здравствуйте'; writeln(d.Count,' ',d.ToString); end.","2 Здравствуйте мир \n");
    result("uses Collections; type P=record x:integer; end; begin var d:=new DynArray<P>(1); var p:P; p.x:=7; d[0]:=p; p.x:=9; var q:=d[0]; q.x:=11; d.Insert(0,q); var a:=d[0]; var b:=d[1]; writeln(a.x,' ',b.x,' ',d.Find(p)); d.Remove(0); a:=d[0]; writeln(a.x); end.","11 7 -1\n7\n");
    result("uses Collections; begin var d:=new DynArray<array of integer>; var a:=Arr(1); d.Add(a); a[0]:=8; var b:=d[0]; writeln(b[0],' ',d.Find(a),' ',d.Find(Arr(8))); end.","8 0 -1\n");
    result("uses Collections; begin var s:=new SimpleSet<integer>; s.Add(3); s.Add(1); s.Add(3); s.Add(2); writeln('[',s.ToString,'] ',s.Contains(3),' ',s.Contains(9)); s.Remove(9); s.Remove(1); s.Add(1); writeln(s.ToString); end.","[3 1 2 ] True False\n3 2 1 \n");
    result("uses Collections; type P=record x:integer; end; begin var s:=new SimpleSet<P>; var p:P; p.x:=7; s.Add(p); p.x:=8; writeln(s.Contains(p)); p.x:=7; writeln(s.Contains(p)); s.Add(p); s.Remove(p); writeln(s.Contains(p)); end.","False\nTrue\nFalse\n");
    result("uses Collections; begin var s:=new SimpleSet<array of integer>; var a:=Arr(1); s.Add(a); s.Add(a); writeln(s.Contains(a),' ',s.Contains(Arr(1))); s.Remove(a); writeln(s.Contains(a)); end.","True False\nFalse\n");
    result("uses Collections; begin var s:=new SimpleSet<string>; var alias:=s; alias.Add('🌍'); alias.Add('🌍'); s.Print; write('|'); s.Println; s.Remove('🌍'); writeln('[',s.ToString,']'); var d:=new DynArray<boolean>; d.Add(true); d.Print; write('|'); d.Println; end.","🌍 |🌍 \n[]\nTrue |True \n");
    result("uses Collections; begin var d:DynArray<integer>; var s:SimpleSet<string>; writeln(d=nil,' ',s=nil); end.","True True\n");
    result("uses Collections; procedure Add(d:DynArray<integer>); begin d.Add(5); end; function Make:SimpleSet<integer>; begin Result:=new SimpleSet<integer>; Result.Add(9); end; begin var d:=new DynArray<integer>; Add(d); var s:=Make; writeln(d[0],' ',s.Contains(9)); end.","5 True\n");
    for (const auto* source : {
        "uses Collections; begin var d:=new DynArray<integer>; d.Insert(0,1); end.",
        "uses Collections; begin var d:=new DynArray<integer>(1); d.Insert(1,2); end.",
        "uses Collections; begin var d:=new DynArray<integer>; d.Remove(0); end.",
        "uses Collections; begin var d:=new DynArray<integer>; writeln(d[0]); end.",
        "uses Collections; begin var d:=new DynArray<integer>(1); d[-1]:=2; end."}) runtime_error(source,"E_BOUNDS");
    runtime_error("uses Collections; begin var d:=new DynArray<integer>(-1); end.","E_RANGE");
    runtime_error("uses Collections; begin var d:=new DynArray<integer>; d.Count:=-1; end.","E_RANGE");
    runtime_error("uses Collections; begin var d:=new DynArray<integer>(2147483647); end.","E_OVERFLOW");
    runtime_error("uses Collections; begin var d:=new DynArray<integer>; d.Capacity:=1048577; end.","E_LIMIT");
    runtime_error("uses Collections; begin var d:DynArray<integer>; d.Count:=1; end.","E_NIL");
    runtime_error("uses Collections; begin var s:SimpleSet<integer>; s.Contains(1); end.","E_NIL");
    compile_error("begin var d:=new DynArray<integer>; end.","E_UNSUPPORTED");
    compile_error("begin writeln(MIN_CAP); end.","E_NAME");
    compile_error("uses Collections; begin var d:=new DynArray<integer>; d.Add('bad'); end.","E_TYPE");
    compile_error("uses Collections; begin var d:=new DynArray<integer>; d.Count(); end.","E_TYPE");
    compile_error("uses Collections; begin var s:=new SimpleSet<integer>(1); end.","E_TYPE");
    compile_error("uses Collections; begin var s:=new Stack<integer>(1); end.","E_TYPE");
    compile_error("uses Collections; begin var s:=new SimpleSet<integer>; s.Remove('bad'); end.","E_TYPE");
    compile_error("uses Collections; begin var s:=new SimpleSet<integer>; writeln(s.Count); end.","E_NAME");
    compile_error("uses Collections; begin var s:=new SimpleSet<integer>; s[0]:=1; end.","E_TYPE");
    compile_error("uses Collections; procedure P(var x:integer); begin end; begin var d:=new DynArray<integer>(1); P(d[0]); end.","E_TYPE");
    compile_error("uses Collections; type P=record x:integer; end; begin var d:=new DynArray<P>(1); d[0].x:=1; end.","E_TYPE");
    result("program BufferRecordPrint;uses Collections;type P=record x:integer;end;begin var s:=new SimpleSet<P>;var item:P;s.Add(item);s.Print;end.","BufferRecordPrint.P ");
    auto program=abc::compile("uses Collections; begin var d:=new DynArray<integer>(1); writeln(d[0]); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::buffer_call) instruction.operand=999;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("uses Collections; begin var s:=new SimpleSet<integer>; s.Add(1); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::buffer_call) instruction.operand=static_cast<std::size_t>(abc::BufferMethod::resize);
    error([&]{abc::verify(program);},"E_BYTECODE");
}

void association_collections() {
    result("uses Collections; begin var m:=new AssocArray<string,integer>; writeln(m['missing'],' [',m.ToString,']'); m['b']:=2; m.Elem['a']:=1; m['b']:=3; writeln(m['b'],' ',m.Elem['a']); write(m.ToString); end.","0 []\n3 1\nb 3\r\na 1\r\n");
    result("uses Collections; begin var m:=new AssocArray<integer,string>(); m.Print; m.Println; writeln('[',m.ToString,']'); m[7]:='Привет 🌍'; m.Print; write('|'); m.Println(); writeln(Length(m.ToString)); end.","[]\n7 Привет 🌍\r\n|7 Привет 🌍\r\n13\n");
    result("uses Collections; type M=AssocArray<integer,int64>; begin var a:=new M; var b:AssocArray<integer,int64>:=a; b[1]:=2147483648; writeln(a=b,' ',a[1]); end.","True 2147483648\n");
    result("uses Collections; begin var m:=new AssocArray<real,integer>; m[1]:=3; m[1.0]:=7; writeln(m[1]); end.","7\n");
    result("uses Collections; begin var m:=new AssocArray<boolean,string>; m[true]:='yes'; m[false]:='no'; writeln(m[false],' ',m[true]); end.","no yes\n");
    result("uses Collections; type P=record x:integer; end; begin var m:=new AssocArray<string,P>; var p:P; p.x:=7; m['p']:=p; p.x:=9; var q:=m['p']; q.x:=11; q:=m['p']; var missing:=m['missing']; missing.x:=4; var again:=m['missing']; writeln(q.x,' ',p.x,' ',again.x); end.","7 9 0\n");
    result("uses Collections; type P=record x:integer; end; begin var m:=new AssocArray<P,string>; var p:P; p.x:=7; m[p]:='first'; p.x:=8; writeln('[',m[p],']'); p.x:=7; m[p]:='updated'; writeln(m[p]); end.","[nil]\nupdated\n");
    result("uses Collections; begin var m:=new AssocArray<array of integer,string>; var a:=Arr(1); m[a]:='stored'; a[0]:=9; writeln(m[a],' [',m[Arr(9)],']'); m[nil]:='nil key'; writeln(m[nil]); end.","stored [nil]\nnil key\n");
    result("uses Collections; begin var m:=new AssocArray<string,array of integer>; var a:=Arr(1); m['a']:=a; a[0]:=8; var b:=m['a']; writeln(b[0],' ',m['missing']=nil); end.","8 True\n");
    result("uses Collections; begin var m:=new AssocArray<string,AssocArray<integer,string>>; var inner:=new AssocArray<integer,string>; inner[1]:='value'; m['inner']:=inner; var alias:=m['inner']; writeln(alias[1],' ',m['missing']=nil); end.","value True\n");
    result("uses Collections; var calls:integer; function Key:string; begin Inc(calls); Result:='key'; end; function V:integer; begin Inc(calls); Result:=9; end; begin var m:=new AssocArray<string,integer>; m[Key()]:=V(); writeln(calls,' ',m['key']); end.","2 9\n");
    result("uses Collections; type M=AssocArray<string,integer>; var m:M; function Update:integer; begin m['key']:=7; Result:=9; end; begin m:=new M; m['key']:=Update(); writeln(m['key']); end.","9\n");
    result("uses Collections; type M=AssocArray<string,integer>; procedure SetValue(m:M); begin m['x']:=4; end; procedure Replace(var m:M); begin m:=new M; m['x']:=9; end; begin var m:=new M; SetValue(m); var old:=m; Replace(m); writeln(old['x'],' ',m['x']); end.","4 9\n");
    result("uses Collections; begin var maps:=new AssocArray<string,integer>[2]; maps[0]:=new AssocArray<string,integer>; maps[0]['x']:=3; writeln(maps[0]['x'],' ',maps[1]=nil); end.","3 True\n");
    runtime_error("uses Collections; begin var m:AssocArray<string,integer>; writeln(m['x']); end.","E_NIL");
    runtime_error("uses Collections; begin var m:AssocArray<string,integer>; m['x']:=1; end.","E_NIL");
    compile_error("begin var m:=new AssocArray<string,integer>; end.","E_UNSUPPORTED");
    compile_error("uses Collections; begin var m:=new AssocArray<string,integer>(1); end.","E_TYPE");
    compile_error("uses Collections; begin var m:=new AssocArray<string,integer>; m[1]:=2; end.","E_TYPE");
    compile_error("uses Collections; begin var m:=new AssocArray<string,integer>; writeln(m[1]); end.","E_TYPE");
    compile_error("uses Collections; begin var m:=new AssocArray<string,integer>; m['x']:='bad'; end.","E_TYPE");
    compile_error("uses Collections; begin var a:=new AssocArray<string,integer>; var b:=new AssocArray<integer,integer>; a:=b; end.","E_TYPE");
    compile_error("uses Collections; begin var a:=new AssocArray<string,integer>; var b:=new AssocArray<string,string>; a:=b; end.","E_TYPE");
    compile_error("uses Collections; begin var m:=new AssocArray<string,integer>; m.ContainsKey('x'); end.","E_NAME");
    compile_error("uses Collections; begin var m:=new AssocArray<string,integer>; writeln(m.Count); end.","E_NAME");
    compile_error("uses Collections; begin var m:=new AssocArray<string,integer>; m.Print(1); end.","E_TYPE");
    compile_error("uses Collections; procedure P(var x:integer); begin end; begin var m:=new AssocArray<string,integer>; P(m['x']); end.","E_TYPE");
    compile_error("uses Collections; type P=record x:integer; end; begin var m:=new AssocArray<string,P>; m['x'].x:=1; end.","E_TYPE");
    result("uses Collections; begin var m:=new AssocArray<array of integer,string>; m.Print; end.","");
    result("uses Collections; begin var m:=new AssocArray<string,array of integer>; m.ToString; end.","");
    auto program=abc::compile("uses Collections; begin var m:=new AssocArray<string,integer>; m['x']:=1; end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::association_call) instruction.operand=999;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("uses Collections; begin var m:=new AssocArray<string,integer>; end.");
    program.types[0].key=abc::Type::unit;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program.types[0].key=static_cast<abc::Type>(64);
    error([&]{abc::verify(program);},"E_BYTECODE");
    abc::ExecutionOptions limits; limits.allocation_limit=3;
    error([&]{(void)run("uses Collections; begin var m:=new AssocArray<string,integer>; m['a']:=1; m['b']:=2; end.","",limits);},"E_LIMIT");
}

void linked_collections() {
    result("uses Collections; begin var l:=new LinkedList<integer>; writeln(l.First=nil,' ',l.Last=nil); l.AddFirst(2); l.AddFirst(1); l.AddLast(3); var n:=l.First; while n<>nil do begin write(n.Value); n:=n.Next; end; write(' '); n:=l.Last; while n<>nil do begin write(n.Value); n:=n.Prev; end; writeln(' ',l.First.Prev=nil,' ',l.Last.Next=nil); end.","True True\n123 321 True True\n");
    result("uses Collections; begin var l:=new LinkedList<integer>; l.AddLast(1); l.AddLast(3); l.AddBefore(l.Last,2); l.AddAfter(l.Last,4); l.AddBefore(l.First,0); l.AddAfter(l.First.Next,8); var n:=l.First; while n<>nil do begin write(n.Value); n:=n.Next; end; writeln; l.Remove(l.First.Next.Next); l.Remove(l.First); l.Remove(l.Last); n:=l.First; while n<>nil do begin write(n.Value); n:=n.Next; end; writeln; end.","018234\n123\n");
    result("uses Collections; begin var l:=new LinkedList<integer>; l.AddLast(1); l.AddLast(2); var old:=l.First; l.RemoveFirst; writeln(old.Value,' ',old.Next.Value,' ',l.First.Prev=nil); l.RemoveLast; writeln(l.First=nil,' ',l.Last=nil,' ',old.Next.Value); l.AddLast(3); writeln(l.First=l.Last); end.","1 2 True\nTrue True 2\nTrue\n");
    result("uses Collections; begin var l:=new LinkedList<integer>; l.AddLast(1); l.AddLast(2); l.AddLast(3); var removed:=l.First.Next; l.Remove(removed); removed.Value:=9; writeln(l.First.Next=l.Last,' ',removed.Prev=l.First,' ',removed.Next=l.Last,' ',removed.Value); end.","True True True 9\n");
    result("uses Collections; type N=LinkedListNode<integer>; begin var a:=new N(1,nil,nil); var b:=new N(2,a,nil); var c:=new N(3,nil,b); b.Value:=7; writeln(b.Prev=a,' ',a.Next=nil,' ',c.Next=b,' ',b.Value); end.","True True True 7\n");
    result("uses Collections; type P=record x:integer; end; begin var p:P; p.x:=7; var l:=new LinkedList<P>; l.AddLast(p); p.x:=9; var q:=l.First.Value; q.x:=11; var stored:=l.First.Value; writeln(stored.x,' ',p.x); l.First.Value:=q; stored:=l.First.Value; writeln(stored.x); end.","7 9\n11\n");
    result("uses Collections; begin var a:=Arr(1); var l:=new LinkedList<array of integer>; l.AddLast(a); a[0]:=8; var b:=l.First.Value; writeln(b[0]); end.","8\n");
    result("uses Collections; function Head:LinkedListNode<integer>; begin var l:=new LinkedList<integer>; l.AddLast(1); l.AddLast(2); Result:=l.First; end; begin var h:=Head; writeln(h.Value,' ',h.Next.Value); end.","1 2\n");
    result("uses Collections; begin var inner:=new LinkedList<integer>; var outer:=new LinkedList<LinkedList<integer>>; outer.AddLast(inner); var same:=outer.First.Value; same.AddLast(4); writeln(inner.First.Value); end.","4\n");
    result("uses Collections; begin var l:=new LinkedList<integer>; writeln('[',l.ToString,']'); l.AddLast(1); l.AddLast(2); l.AddLast(3); writeln('[',l.ToString(),']'); l.Print; write('|'); l.Println; end.","[]\n[3 ]\n3 |3 \n");
    result("uses Collections; begin var a:=new LinkedList<integer>; var b:=new LinkedList<integer>; a.AddLast(1); a.AddLast(2); b.AddLast(8); b.AddLast(9); a.AddBefore(b.Last,7); var n:=a.First; while n<>nil do begin write(n.Value); n:=n.Next; end; write(' '); n:=b.First; while n<>nil do begin write(n.Value); n:=n.Next; end; writeln; end.","12 879\n");
    for (const auto* source : {
        "uses Collections; begin var l:=new LinkedList<integer>; l.RemoveFirst; end.",
        "uses Collections; begin var l:=new LinkedList<integer>; l.RemoveLast; end."}) runtime_error(source,"E_EMPTY");
    for (const auto* source : {
        "uses Collections; begin var l:LinkedList<integer>; l.AddFirst(1); end.",
        "uses Collections; begin var l:=new LinkedList<integer>; l.Remove(nil); end.",
        "uses Collections; begin var l:=new LinkedList<integer>; l.AddBefore(nil,1); end.",
        "uses Collections; begin var n:LinkedListNode<integer>; writeln(n.Value); end.",
        "uses Collections; begin var n:LinkedListNode<integer>; n.Value:=1; end."}) runtime_error(source,"E_NIL");
    compile_error("begin var l:=new LinkedList<integer>; end.","E_UNSUPPORTED");
    compile_error("uses Collections; begin var n:=new LinkedListNode<integer>; end.","E_TYPE");
    compile_error("uses Collections; begin var n:=new LinkedListNode<integer>(1,nil); end.","E_TYPE");
    compile_error("uses Collections; begin var d:=new DynArray<integer>(1,2); end.","E_TYPE");
    compile_error("uses Collections; begin var l:=new LinkedList<integer>; l.AddLast('bad'); end.","E_TYPE");
    compile_error("uses Collections; begin var l:=new LinkedList<integer>; var n:=new LinkedListNode<string>('x',nil,nil); l.Remove(n); end.","E_TYPE");
    compile_error("uses Collections; begin var l:=new LinkedList<integer>; l.First:=nil; end.","E_TYPE");
    compile_error("uses Collections; begin var n:=new LinkedListNode<integer>(1,nil,nil); n.Next:=nil; end.","E_TYPE");
    compile_error("uses Collections; begin var l:=new LinkedList<integer>; l.First(); end.","E_TYPE");
    compile_error("uses Collections; begin var l:=new LinkedList<integer>; writeln(l.Count); end.","E_NAME");
    result("program BufferRecordPrint;uses Collections;type P=record x:integer;end;begin var l:=new LinkedList<P>;var item:P;l.AddLast(item);l.Print;end.","BufferRecordPrint.P ");
    compile_error("uses Collections; procedure P(var x:integer); begin end; begin var l:=new LinkedList<integer>; l.AddLast(1); P(l.First.Value); end.","E_TYPE");
    const std::string cycle="uses Collections; begin var l:=new LinkedList<integer>; l.AddLast(1); l.AddLast(2); var n:=new LinkedListNode<integer>(4,l.Last,l.First); l.AddBefore(n,3); l.ToString; end.";
    abc::ExecutionOptions limits; limits.instruction_limit=200;
    error([&]{(void)run(cycle,"",limits);},"E_LIMIT");
    limits={}; int polls=0; limits.cancelled=[&]{return ++polls>100;};
    error([&]{(void)run(cycle,"",limits);},"E_CANCELLED");
    limits={}; limits.allocation_limit=4;
    error([&]{(void)run("uses Collections; begin var l:=new LinkedList<integer>; var i:=0; while i<10 do begin l.AddLast(i); l.RemoveFirst; Inc(i); end; end.","",limits);},"E_LIMIT");
    try { (void)run("uses Collections;\nbegin\n var l:=new LinkedList<integer>;\n l.RemoveFirst; end."); require(false,"Expected empty-list error"); }
    catch (const abc::Error& caught) {
        require(caught.code=="E_EMPTY" && caught.location.line==4 && std::string(caught.what())=="Linked list is empty" && caught.russian=="Связанный список пуст","Empty-list diagnostic retains both languages and position");
    }
    auto program=abc::compile("uses Collections; begin var l:=new LinkedList<integer>; l.AddLast(1); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::linked_call) instruction.operand=999;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("uses Collections; begin var l:=new LinkedList<integer>; end.");
    program.types[1].key=abc::Type::integer;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("uses Collections; begin var n:LinkedListNode<integer>; end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::make_default) instruction.operand=1;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("uses Collections; begin var l:=new LinkedList<integer>; end.");
    std::weak_ptr<abc::Aggregate> retained;
    {
        abc::Values values{program,16}; abc::LinkedRuntime runtime{values,{}};
        auto a=runtime.node(static_cast<abc::Type>(64),std::int32_t{1});
        auto b=runtime.node(static_cast<abc::Type>(64),std::int32_t{2},a,a);
        a->links->prev=b; a->links->next=b; retained=a;
    }
    require(retained.expired(),"Node arena releases cyclic links when execution ends");
}

void single_nodes() {
    result("uses Collections; begin var tail:=new SingleNode<integer>(3,nil); var head:=new SingleNode<integer>(1,tail); head.Next:=new SingleNode<integer>(2,tail); var n:=head; while n<>nil do begin write(n.Data); n:=n.Next; end; writeln; head.Next:=nil; writeln(head.Next=nil,' ',tail.Data); end.","123\nTrue 3\n");
    result("uses Collections; begin var n:=new SingleNode<string>('Привет 🌍',nil); var alias:=n; alias.Data:='изменено'; n.Next:=n; writeln(n.Data,' ',n.Next=n,' ',alias=n); n.Next:=nil; end.","изменено True True\n");
    result("uses Collections; type N=SingleNode<int64>; begin var n:=new N(2147483648,nil); var m:SingleNode<int64>:=n; m.Data:=1; writeln(n.Data); end.","1\n");
    result("uses Collections; type P=record x:integer; end; begin var p:P; p.x:=7; var n:=new SingleNode<P>(p,nil); p.x:=9; var q:=n.Data; q.x:=11; var stored:=n.Data; writeln(stored.x,' ',p.x); n.Data:=q; stored:=n.Data; writeln(stored.x); end.","7 9\n11\n");
    result("uses Collections; begin var a:=Arr(1); var n:=new SingleNode<array of integer>(a,nil); a[0]:=8; var b:=n.Data; writeln(b[0]); end.","8\n");
    result("uses Collections; begin var inner:=new SingleNode<integer>(4,nil); var outer:=new SingleNode<SingleNode<integer>>(inner,nil); var alias:=outer.Data; alias.Data:=5; writeln(inner.Data); end.","5\n");
    result("uses Collections; function Head:SingleNode<integer>; begin var t:=new SingleNode<integer>(2,nil); Result:=new SingleNode<integer>(1,t); end; begin var n:=Head; writeln(n.Data,' ',n.Next.Data); end.","1 2\n");
    result("uses Collections; begin var a:=new SingleNode<integer>[2]; a[0]:=new SingleNode<integer>(7,nil); writeln(a[0].Data,' ',a[1]=nil); end.","7 True\n");
    result("uses Collections; type N=SingleNode<integer>; var n:N; var calls:integer; function Receiver:N; begin Inc(calls); Result:=n; end; function Value:integer; begin Inc(calls); Result:=9; end; begin n:=new N(1,nil); Receiver().Data:=Value(); writeln(calls,' ',n.Data); end.","2 9\n");
    for (const auto* source : {
        "uses Collections; begin var n:SingleNode<integer>; writeln(n.Data); end.",
        "uses Collections; begin var n:SingleNode<integer>; n.Data:=1; end.",
        "uses Collections; begin var n:SingleNode<integer>; n.Next:=nil; end."}) runtime_error(source,"E_NIL");
    compile_error("begin var n:=new SingleNode<integer>(1,nil); end.","E_UNSUPPORTED");
    compile_error("uses Collections; begin var n:=new SingleNode<integer>; end.","E_TYPE");
    compile_error("uses Collections; begin var n:=new SingleNode<integer>(1,nil,nil); end.","E_TYPE");
    compile_error("uses Collections; begin var n:=new SingleNode<integer>(1,nil); n.Data:='bad'; end.","E_TYPE");
    compile_error("uses Collections; begin var n:=new SingleNode<integer>(1,nil); n.Next:=new SingleNode<string>('x',nil); end.","E_TYPE");
    compile_error("uses Collections; begin var n:=new SingleNode<integer>(1,nil); n.Next:=new LinkedListNode<integer>(2,nil,nil); end.","E_TYPE");
    compile_error("uses Collections; begin var n:=new SingleNode<integer>(1,nil); writeln(n.Value); end.","E_NAME");
    compile_error("uses Collections; begin var n:=new SingleNode<integer>(1,nil); writeln(n.Prev); end.","E_NAME");
    compile_error("uses Collections; begin var n:=new SingleNode<integer>(1,nil); n.Next(); end.","E_TYPE");
    compile_error("uses Collections; procedure P(var x:integer); begin end; begin var n:=new SingleNode<integer>(1,nil); P(n.Data); end.","E_TYPE");
    auto program=abc::compile("uses Collections; begin var n:=new SingleNode<integer>(1,nil); n.Next:=nil; end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::linked_call) instruction.operand=static_cast<std::size_t>(abc::LinkedMethod::prev);
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("uses Collections; begin var n:SingleNode<integer>; end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::make_default) instruction.operand=1;
    error([&]{abc::verify(program);},"E_BYTECODE");
    std::weak_ptr<abc::Aggregate> retained;
    {
        abc::Values values{program,16}; abc::LinkedRuntime runtime{values,{}};
        auto n=runtime.node(static_cast<abc::Type>(64),std::int32_t{1});
        n->links->next=n; retained=n;
    }
    require(retained.expired(),"Single-node self-reference releases with the execution arena");
    abc::ExecutionOptions limits; limits.instruction_limit=200;
    error([&]{(void)run("uses Collections; begin var n:=new SingleNode<integer>(1,nil); n.Next:=n; while n<>nil do n:=n.Next; end.","",limits);},"E_LIMIT");
}

void library_bytecode() {
    auto program = abc::compile("begin writeln(Length('abc')); end.");
    std::size_t call = 0;
    while (program.code[call].op != abc::Op::call_builtin) ++call;
    const auto valid_call = program.code[call];
    program.code[call].operand = std::numeric_limits<std::size_t>::max();
    error([&] { abc::verify(program); }, "E_BYTECODE");
    program.code[call] = valid_call;
    program.code[call].type = abc::Type::real;
    error([&] { abc::verify(program); }, "E_BYTECODE");
    program.code[call] = valid_call;
    program.constants.front() = std::int32_t{3};
    program.code.front().type = abc::Type::integer;
    error([&] { abc::verify(program); }, "E_BYTECODE");
    program.code = {valid_call, {abc::Op::halt, abc::Type::invalid, 0, {}}};
    error([&] { std::istringstream in; std::ostringstream out; abc::execute(program, in, out); }, "E_BYTECODE");
    result("begin writeln(Pos('" + std::string(10000, 'a') + "b','" + std::string(100000, 'a') + "')); end.", "0\n");
    result("begin writeln(LastPos('" + std::string(10000, 'a') + "b','" + std::string(100000, 'a') + "')); end.", "0\n");
    program = abc::compile("begin writeln(Sign(1.0)); end.");
    program.constants.front() = std::numeric_limits<float>::quiet_NaN();
    error([&] { abc::verify(program); }, "E_BYTECODE");
    const std::u16string invalid(1, char16_t{0xd800});
    try { (void)abc::to_utf8(invalid); require(false, "Strict encoding must reject an unpaired surrogate"); }
    catch (const std::invalid_argument&) { require(true, "Strict encoding still rejects invalid UTF-16"); }
}

void bilingual_diagnostics() {
    try { (void)run("begin\n  var zero := 0;\n  Writeln(10 div zero);\nend."); require(false, "Expected division failure"); }
    catch (const abc::Error& caught) {
        require(caught.code == "E_DIV_ZERO" && caught.location.line == 3, "Runtime failure retains code and source line");
        const auto message = abc::format_diagnostic(caught, "Тест.pas");
        require(message.find("Тест.pas:3:") == 0 && message.find("EN: Division by zero") != std::string::npos
            && message.find("RU: Деление на ноль") != std::string::npos, "Both languages and Cyrillic filename survive formatting");
    }
    try { (void)run("begin var n: integer; readln(n); end.", "2147483648\n"); require(false, "Expected input failure"); }
    catch (const abc::Error& caught) {
        require(caught.russian == "Введённое значение не соответствует типу integer"
            && std::string(caught.what()) == "Input does not fit integer", "Input error retains declared type in both languages");
    }
    abc::ExecutionOptions options;
    options.instruction_limit = 10;
    try { (void)run("begin while true do begin end; end.", "", options); require(false, "Expected limit failure"); }
    catch (const abc::Error& caught) {
        require(caught.russian == "Превышен предел числа выполняемых инструкций", "Instruction limit has a Russian explanation");
    }
}

void verifier() {
    auto program = abc::compile("begin writeln(1 + 2); end.");
    program.code.front().type = abc::Type::real;
    error([&] { abc::verify(program); }, "E_BYTECODE");
    error([&] { std::istringstream in; std::ostringstream out; abc::execute(program, in, out); }, "E_BYTECODE");
    error([] { abc::verify({}); }, "E_BYTECODE");
    program = abc::compile("begin end.");
    program.code[0].op = static_cast<abc::Op>(999);
    error([&] { abc::verify(program); }, "E_BYTECODE");
    program.code = {{abc::Op::jump, abc::Type::invalid, 999, {}}};
    error([&] { abc::verify(program); }, "E_BYTECODE");
    program.code = {{abc::Op::print, abc::Type::integer, 0, {}}, {abc::Op::halt, abc::Type::invalid, 0, {}}};
    error([&] { abc::verify(program); }, "E_BYTECODE");
    program.constants = {true, std::int32_t{1}};
    program.code = {{abc::Op::push, abc::Type::boolean, 0, {}}, {abc::Op::jump_false, abc::Type::invalid, 3, {}},
        {abc::Op::push, abc::Type::integer, 1, {}}, {abc::Op::halt, abc::Type::invalid, 0, {}}};
    error([&] { abc::verify(program); }, "E_BYTECODE");
    // Invalid unreachable instructions must still be rejected.
    program.code = {{abc::Op::halt, abc::Type::invalid, 0, {}}, {abc::Op::load, abc::Type::integer, 999, {}}};
    error([&] { abc::verify(program); }, "E_BYTECODE");
    program.code = {{abc::Op::newline, abc::Type::invalid, 0, {}}};
    error([&] { abc::verify(program); }, "E_BYTECODE");
    program.constants = {std::int64_t{42}};
    program.code = {{abc::Op::push, abc::Type::int64, 0, {}}, {abc::Op::convert, abc::Type::int64, 0, {}},
        {abc::Op::print, abc::Type::int64, 0, {}}, {abc::Op::halt, abc::Type::invalid, 0, {}}};
    std::istringstream in;
    std::ostringstream out;
    abc::execute(program, in, out);
    require(out.str() == "42", "Verifier and runtime agree on identity conversion");
}
void random_library() {
    result("begin Randomize(1); Writeln(Random(100),' ',Random(100),' ',Random(100),' ',Random(100),' ',Random(100)); SetRandomSeed(1); Writeln(Random(100)); end.","24 11 46 77 65\n24\n");
    result("begin Randomize(1); Writeln(Abs(Random-0.24866858415709278)<1e-16); Randomize(0); Writeln(Random(100)); end.","True\n72\n");
    result("function Take:integer; begin Result:=Random(100); end; begin Randomize(1); Writeln(Take(),' ',Random(100),' ',Take()); PABCSystem.Randomize(1); Writeln(PABCSystem.Random(100)); end.","24 11 46\n24\n");
    result("begin Randomize(1); Writeln(Random(0),' ',Random(100)); Randomize(1); Writeln(Random(1),' ',Random(100)); Randomize(1); Writeln(Random(2,2),' ',Random(100)); Randomize(1); Writeln(Random('a','a'),' ',Random(100)); end.","0 11\n0 11\n2 11\na 11\n");
    result("begin Randomize(-1); var a:=Random(100); Randomize(1); Writeln(a=Random(100)); Randomize(-2147483648); var b:=Random(100); Randomize(MaxInt); Writeln(b=Random(100)); end.","True\nTrue\n");
    result("begin Randomize(1); Writeln(Random(-2147483648,2147483646)); Randomize(1); var a:=Random(3,1); Randomize(1); Writeln(a=Random(1,3)); end.","-534011720\nTrue\n");
    result("begin Randomize(1); Writeln(Random('Я','А')); Randomize(1); var n:=Ord(Random(#0,#65535)); Writeln(n<=65535); end.","З\nTrue\n");
    result("begin Randomize(1); var x:=Random(-5.0); Randomize(1); Writeln(x=Random(5.0)); Randomize(1); var y:=Random(5.0,1.0); Randomize(1); Writeln(y=Random(1.0,5.0)); Randomize(1); Writeln(Random(2.0,2.0),' ',Random(100)); end.","True\nTrue\n2 11\n");
    result("begin Randomize(1); Writeln(RandomReal(0,1),' ',RandomReal(0,1,3)); Randomize(1); Writeln(RandomReal(2.736,2.737)); Randomize(1); Writeln(RandomReal(10,0)); Randomize(1); var x:=RandomReal(2,4,-1); Randomize(1); Writeln(x=Random(2.0,4.0)); end.","0.25 0.111\n2.736\n0\nTrue\n");
    result("begin Randomize; var valid:=true; for var i:=1 to 200 do begin var n:=Random(-2147483648,2147483646); valid:=valid and (n>=-2147483648) and (n<=2147483646); var x:=Random; valid:=valid and (x>=0) and (x<1); end; Writeln(valid); Randomize(); Writeln(Random(1)); end.","True\n0\n");
    result("begin Randomize(1); var a:=new integer[3]; for var i:=0 to 2 do a[i]:=Random(100); Writeln(a[0],' ',a[1],' ',a[2]); end.","24 11 46\n");
    result("uses Arrays; begin Randomize(1); var a:=CreateRandomIntegerArray(3); Writeln(a[0],' ',a[1],' ',a[2]); Randomize(1); var b:=ArrRandomInteger(3); Writeln(b[0],' ',b[1],' ',b[2]); Randomize(1); FillByRandom(b); Writeln(b[0],' ',b[1],' ',b[2]); end.","24 11 46\n25 11 47\n24 11 46\n");
    result("uses Arrays; begin Randomize(1); var a:=Arrays.CreateRandomIntegerArray(2,10,12); Writeln(a[0],' ',a[1]); Randomize(1); Arrays.FillByRandom(a,12,10); Writeln(a[0],' ',a[1]); end.","10 10\n10 10\n");
    result("uses Arrays; begin Randomize(1); var a:=CreateRandomRealArray(2,10,20); Randomize(1); var x:=Random*10; var y:=Random*10; Writeln(a[0]=x,' ',a[1]=y,' ',a[0]<10); Randomize(1); FillByRandom(a,20,10); Writeln(a[0]<0); end.","True True True\nTrue\n");
    result("begin Randomize(1); var a:=ArrRandomReal(2); Writeln(a[0],' ',a[1]); Randomize(1); var b:=ArrRandomReal(2,3); Writeln(b[0],' ',b[1]); Randomize(1); var c:=PABCSystem.ArrRandomReal(2,0,1); Writeln(c[0],' ',c[1]); end.","2.49 1.11\n2.487 1.107\n0.25 0.11\n");
    result("begin Randomize(1); var a:=ArrRandom(3,1); Writeln(a[0],' ',a[1],' ',a[2]); Writeln(Length(ArrRandom),' ',Length(ArrRandomInteger),' ',Length(ArrRandomReal)); end.","25 12 47\n10 10 10\n");
    result("begin Randomize(1); var a:=new real[2]; a.FillRandom(10,20); Randomize(1); Writeln(a[0]=Random(10.0,20.0),' ',a[1]=Random(10.0,20.0)); var b:=new integer[2]; Randomize(1); FillRandom(b,0,99); Writeln(b[0],' ',b[1]); end.","True True\n24 11\n");
    result("uses Arrays; var calls:string; function N:integer; begin calls:=calls+'N'; Result:=2; end; function L:integer; begin calls:=calls+'L'; Result:=0; end; function H:integer; begin calls:=calls+'H'; Result:=99; end; begin Randomize(1); var a:=CreateRandomIntegerArray(N(),L(),H()); Writeln(calls,' ',a[0],' ',a[1]); end.","NLH 24 11\n");
    result("uses Arrays; var a:array of integer; function Low:integer; begin SetLength(a,0); Result:=0; end; begin a:=new integer[2]; var alias:=a; Randomize(1); FillByRandom(a,Low(),99); Writeln(Length(a),' ',alias[0],' ',alias[1]); end.","0 24 11\n");
    result("uses Arrays; begin Randomize(1); var a:=CreateRandomIntegerArray(0,0,MaxInt); FillByRandom(a,0,MaxInt); var b:=ArrRandomReal(0,0,1,99); Writeln(Length(a),' ',Length(b),' ',Random(100)); end.","0 0 24\n");
    for (const auto* source:{"uses Arrays; begin var a:=CreateRandomIntegerArray(-1); end.","begin var a:=ArrRandom(-1); end."}) runtime_error(source,"E_RANGE");
    runtime_error("uses Arrays; begin var a:array of integer; FillByRandom(a); end.","E_NIL");
    runtime_error("begin var a:array of real; a.FillRandom(0,1); end.","E_NIL");
    runtime_error("uses Arrays; begin var a:=CreateRandomIntegerArray(1,0,MaxInt); end.","E_OVERFLOW");
    compile_error("begin var a:=CreateRandomIntegerArray(3); end.","E_NAME");
    compile_error("begin var a:=Arr(1); FillByRandom(a); end.","E_NAME");
    compile_error("uses Arrays; begin var a:=new byte[2]; FillByRandom(a); end.","E_TYPE");
    compile_error("uses Arrays; begin var a:=new integer[2]; FillByRandom(a,1.5,2.5); end.","E_TYPE");
    compile_error("begin var a:=ArrRandomInteger(3,2); end.","E_TYPE");
    compile_error("begin var a:=ArrRandomReal(3,2.5); end.","E_TYPE");
    for (const auto* source:{"begin var n:integer:=Random; end.","begin var n:=Random(true); end.",
        "begin Randomize('seed'); end.","begin SetRandomSeed(); end.","begin Writeln(Random('ab','cd')); end.",
        "begin Writeln(RandomReal(0,1,'two')); end."}) compile_error(source,"E_TYPE");
    runtime_error("begin Randomize(1); Random(-1); end.","E_RANGE");
    runtime_error("begin Randomize(1); Random(0,MaxInt); end.","E_OVERFLOW");
    runtime_error("begin Randomize(1); RandomReal(0,1,16); end.","E_RANGE");
    runtime_error("begin Randomize(1); Random(-MaxReal,MaxReal); end.","E_OVERFLOW");
    {
        abc::RandomContext first,second; first.seed(1); second.seed(1);
        error([&]{(void)first.range(2,1,{});},"E_RANGE");
        require(first.unit({})==second.unit({}),"Rejected random bounds do not advance seeded state");
        first.seed(1); second.seed(1);
        require(first.range(0,0,{})==0 && first.unit({})!=second.unit({}),"Zero random bound consumes one compatibility sample");
    }
    auto program=abc::compile("begin var x:=Random; var n:=Random(10); var c:=Random('a','z'); end.");
    require(program.locals[0].type==abc::Type::real && program.locals[1].type==abc::Type::integer && program.locals[2].type==abc::Type::character,"Random overload result types are known before execution");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::call_builtin) { instruction.type=abc::Type::boolean; break; }
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("uses Arrays; begin var a:=CreateRandomIntegerArray(3); end.");
    require(program.types[0].kind==abc::CompoundKind::array && program.types[0].element==abc::Type::integer,"Random array element type is fixed before execution");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::random_array) instruction.operand=static_cast<std::size_t>(abc::RandomArrayMethod::rounded_real);
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("uses Arrays; begin var a:=new real[1]; FillByRandom(a); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::fill_random_array) instruction.operand=999;
    error([&]{abc::verify(program);},"E_BYTECODE");
    abc::ExecutionOptions limit; limit.allocation_limit=5;
    error([&]{(void)run("begin var a:=ArrRandom(20); end.","",limit);},"E_LIMIT");
    limit={}; int polled=0; limit.cancelled=[&]{return ++polled>10;};
    error([&]{(void)run("begin var a:=ArrRandom(2000); end.","",limit);},"E_CANCELLED");
    try { (void)run("begin\n Randomize(1);\n Random(-1);\nend."); require(false,"Expected random range diagnostic"); }
    catch (const abc::Error& caught) { require(caught.code=="E_RANGE" && caught.location.line==3 && caught.russian=="Некорректные границы генератора случайных чисел","Random errors carry source position and both languages"); }
    std::istringstream input; std::ostringstream output;
    error([&]{abc::execute(abc::compile("begin Writeln('must not run'); var n:integer:=Random; end."),input,output);},"E_TYPE");
    require(output.str().empty(),"Random overload result types are checked before any output");
}

void unsigned_integers() {
    result("begin var w:longword; var u:uint64; Writeln(w,' ',u); w:=4294967295; u:=18446744073709551615; Writeln(w,' ',u); end.","0 0\n4294967295 18446744073709551615\n");
    result("begin var w:=longword(4294967295); Writeln(w+1,' ',w-longword(1),' ',w*longword(2),' ',-w,' ',w div longword(2)); end.","4294967296 4294967294 8589934590 -4294967295 2147483647\n");
    result("begin var u:=MaxUInt64; Writeln(u+0,' ',u-1,' ',u div 2,' ',u mod 2); Writeln(u>18446744073709551614,' ',u=u,' ',uint64(0)*u); end.","18446744073709551615 18446744073709551614 9223372036854775807 1\nTrue True 0\n");
    result("begin Writeln(Sqr(MaxWord),' ',Sqr(MaxLongWord),' ',Sqr(uint64(4294967295))); Writeln(Abs(MaxUInt64),' ',Sign(MaxUInt64),' ',Ord(MaxUInt64)); end.","4294836225 18446744065119617025 18446744065119617025\n18446744073709551615 1 18446744073709551615\n");
    result("begin Writeln(Min(MaxUInt64,1),' ',Max(uint64(0),MaxUInt64,1),' ',Min(MaxLongWord,1),' ',Min(MaxLongWord,-1)); end.","1 18446744073709551615 1 -1\n");
    result("begin Writeln(Pred(MaxUInt64),' ',Succ(uint64(0)),' ',Succ(longword(4294967294)),' ',Pred(MaxLongWord)); Writeln(+MaxUInt64,' ',-uint64(0)); end.","18446744073709551614 1 4294967295 4294967294\n18446744073709551615 0\n");
    result("begin var u:=MaxUInt64; Dec(u); Inc(u,-1); Dec(u,-1); Writeln(u); u:=9223372036854775808; Inc(u,-9223372036854775808); Writeln(u); var w:longword:=2147483648; Inc(w,-2147483648); Writeln(w); end.","18446744073709551614\n0\n0\n");
    result("begin var w:longword:=MaxByte; var u:uint64:=w; var n:int64:=w; var r:real:=MaxUInt64; Writeln(w,' ',u,' ',n,' ',r>1e19); Writeln(byte(uint64(255)),' ',integer(longword(123)),' ',int64(MaxInt),' ',integer(true),' ',Chr(uint64(65))); end.","255 255 255 True\n255 123 2147483647 1 A\n");
    result("function Next(u:uint64):uint64; begin Result:=u+1; end; procedure Advance(var w:longword); begin Inc(w); end; begin var w:longword:=4294967294; Advance(w); Writeln(w,' ',Next(MaxInt64)); end.","4294967295 9223372036854775808\n");
    result("type R=record u:uint64; w:longword; end; begin var r:R; r.u:=MaxUInt64; r.w:=MaxLongWord; var copy:=r; Dec(copy.u); Dec(copy.w); Writeln(r.u,' ',copy.u,' ',r.w,' ',copy.w); end.","18446744073709551615 18446744073709551614 4294967295 4294967294\n");
    result("begin var a:=Arr(1,MaxUInt64); Writeln(a[0],' ',a[1]); var b:=Arr(-1,MaxLongWord); Writeln(b[0],' ',b[1]); var l:=new List<uint64>; l.Add(MaxUInt64); l.Add(0); Sort(l); Writeln(l[0],' ',l[1]); end.","1 18446744073709551615\n-1 4294967295\n0 18446744073709551615\n");
    result("uses Collections; begin var s:=new Stack<uint64>; s.Push(MaxUInt64); Writeln(s.Pop); var m:=new AssocArray<uint64,longword>; Writeln(m[MaxUInt64]); m[MaxUInt64]:=MaxLongWord; Writeln(m[MaxUInt64]); end.","18446744073709551615\n0\n4294967295\n");
    result("begin for var u:=MaxUInt64-1 to MaxUInt64 do Writeln(u); for var u:uint64:=0 downto 0 do Writeln(u); for var w:longword:=4294967294 to MaxLongWord do Writeln(w); end.","18446744073709551614\n18446744073709551615\n0\n4294967294\n4294967295\n");
    result("begin for var u:=18446744073709551615 to 18446744073709551615 do Writeln(u); for var w:longword:=0 downto 0 do Writeln(w); foreach var u:uint64 in Arr(MaxWord,word(1)) do Writeln(u); end.","18446744073709551615\n0\n65535\n1\n");
    result("begin var w:longword; var u:uint64; Readln(w); Readln(u); Writeln(w,' ',u); end.","4294967295 18446744073709551615\n","4294967295\n18446744073709551615\n");
    result("begin Writeln(MaxByte,' ',MaxShortInt,' ',MaxSmallInt,' ',MaxWord,' ',PABCSystem.MaxLongWord,' ',PABCSystem.MaxUInt64); Writeln(Ord(END_OF_LINE_SYMBOL),' ',__IS_SYSTEM_MODULE,' ',Pos('№',AllDelimiters)>0); end.","255 127 32767 65535 4294967295 18446744073709551615\n10 True True\n");
    result("function MaxByte:integer; begin Result:=7; end; begin Writeln(MaxByte,' ',PABCSystem.MaxByte); end.","7 255\n");
    compile_error("function MaxUInt64(x:integer):integer; begin Result:=x; end; begin Writeln(MaxUInt64); end.","E_TYPE");
    for (const auto* source:{"begin var u:uint64:=-1; end.","begin var w:longword:=4294967296; end.","begin var u:uint64:=18446744073709551616; end."}) compile_error(source,"E_RANGE");
    for (const auto* source:{"begin var n:int64:=1; var u:uint64:=n; end.","begin var u:=MaxUInt64; var n:int64:=u; end.",
        "begin var u:=MaxUInt64; var n:integer:=1; Writeln(u+n); end.","begin for var u:uint64:=0 to 1 do Inc(u); end.",
        "procedure P(var n:int64); begin end; begin var u:uint64; P(u); end."}) compile_error(source,"E_TYPE");
    for (const auto* source:{"begin Writeln(MaxUInt64+1); end.","begin Writeln(uint64(0)-1); end.",
        "begin Writeln(MaxUInt64*2); end.","begin Writeln(Sqr(uint64(4294967296))); end.",
        "begin Writeln(uint64(-1)); end.","begin Writeln(longword(-1)); end.","begin Writeln(longword(MaxUInt64)); end.",
        "begin Writeln(byte(MaxUInt64)); end.","begin Writeln(int64(MaxUInt64)); end.","begin Writeln(integer(MaxLongWord)); end.",
        "begin Writeln(-uint64(1)); end.","begin Writeln(Succ(MaxUInt64)); end.","begin Writeln(Pred(uint64(0))); end.",
        "begin var u:=MaxUInt64; Inc(u); end.","begin var u:uint64; Dec(u); end.",
        "begin var w:=MaxLongWord; Inc(w); end.","begin var w:longword; Dec(w); end."}) runtime_error(source,"E_OVERFLOW");
    runtime_error("begin Writeln(MaxUInt64 div 0); end.","E_DIV_ZERO");
    runtime_error("begin Writeln(MaxUInt64 mod 0); end.","E_DIV_ZERO");
    runtime_error("begin var l:=new List<uint64>; l.Add(1); foreach var u in l do Inc(l[0]); end.","E_MODIFIED");
    auto program=abc::compile("begin var u:=18446744073709551615; var w:=MaxLongWord; var sum:=w+w; var square:=Sqr(MaxWord); var least:=Min(u,1); end.");
    require(program.locals[0].type==abc::Type::uint64 && program.locals[1].type==abc::Type::longword && program.locals[2].type==abc::Type::int64 && program.locals[3].type==abc::Type::uint64 && program.locals[4].type==abc::Type::uint64,"Unsigned literals, arithmetic, Sqr(word) and Min results have exact static types");
    program=abc::compile("begin var u:=MaxUInt64; Writeln(u-1); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::subtract) instruction.type=abc::Type::longword;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin var u:uint64; Inc(u); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::increment) instruction.type=abc::Type::longword;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin var b:boolean; Inc(b); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::increment) instruction.type=abc::Type::integer;
    error([&]{abc::verify(program);},"E_BYTECODE");
}

void small_integers() {
    result("begin Writeln(Succ(false),' ',Succ(true),' ',Pred(false),' ',Pred(true)); var b:boolean; Inc(b); Writeln(b); Inc(b); Writeln(b); Dec(b); Writeln(b); Dec(b); Writeln(b); end.","True False True False\nTrue\nFalse\nTrue\nFalse\n");
    result("begin Writeln(false<true,' ',false<=false,' ',true>false,' ',true>=true); for var b:=false to true do Write(Ord(b)); Write(' '); for var b:=true downto false do Write(Ord(b)); Writeln; for var b:=true to false do Write('bad'); for var b:=false downto true do Write('bad'); end.","True True True True\n01 10\n");
    result("begin for var b:=true to true do Writeln(b); for var b:=false downto false do Writeln(b); var count:=0; for var b:=false to true do begin Inc(count); if not b then continue; Write(b); end; Writeln(' ',count); end.","True\nFalse\nTrue 2\n");
    result("type R=record b:boolean; end; procedure Flip(var b:boolean); begin Dec(b); end; begin var r:R; Flip(r.b); var a:=Arr(true,false); Inc(a[0]); Dec(a[1]); Writeln(r.b,' ',a[0],' ',a[1]); end.","True False True\n");
    runtime_error("begin var l:=new List<boolean>; l.Add(true); foreach var b in l do Dec(l[0]); end.","E_MODIFIED");
    compile_error("begin var b:boolean; Inc(b,1); end.","E_TYPE");
    compile_error("begin var b:boolean; Dec(b,false); end.","E_TYPE");
    compile_error("begin for var b:=false to true do Inc(b); end.","E_TYPE");
    result("begin var b:byte; var s:shortint; var n:smallint; Writeln(b,' ',s,' ',n); b:=255; s:=-128; n:=-32768; Writeln(b,' ',s,' ',n); end.","0 0 0\n255 -128 -32768\n");
    result("begin var b:=byte(255); var s:=shortint(-128); var n:=smallint(-32768); Writeln(b+1,' ',s-1,' ',n-1,' ',-b,' ',b div 2,' ',s mod 3); end.","256 -129 -32769 -255 127 -2\n");
    result("procedure P(var b:byte; var s:shortint; var n:smallint; var w:word); begin Inc(b); Inc(s); Inc(n); Inc(w); end; begin var b:=byte(1); var pb:=+b; var ps:=+shortint(-2); var pn:=+smallint(-3); var pw:=+word(4); P(pb,ps,pn,pw); Writeln(b,' ',pb,' ',ps,' ',pn,' ',pw); end.","1 2 -1 -2 5\n");
    result("begin var b:=byte(65); var w:word:=b; var s:smallint:=b; var i:integer:=b; var n:int64:=b; var r:real:=b; Writeln(w,' ',s,' ',i,' ',n,' ',r,' ',Chr(b)); end.","65 65 65 65 65 A\n");
    result("begin var s:=shortint(-12); var n:smallint:=s; var i:integer:=n; var big:int64:=n; var r:real:=n; Writeln(s,' ',n,' ',i,' ',big,' ',r,' ',IntToStr(s)); end.","-12 -12 -12 -12 -12 -12\n");
    result("begin Writeln(Abs(shortint(-127)),' ',Abs(smallint(-32767)),' ',Abs(byte(255)),' ',Abs(word(65535))); Writeln(Sign(shortint(-1)),' ',Sign(byte(0)),' ',Sign(word(65535))); Writeln(Sqr(byte(255)),' ',Sqr(shortint(-128)),' ',Sqr(smallint(-32768))); end.","127 32767 255 65535\n-1 0 1\n65025 16384 1073741824\n");
    result("begin Writeln(Min(byte(1),byte(2)),' ',Max(shortint(-1),shortint(1)),' ',Min(smallint(-32768),smallint(1)),' ',Max(word(65535),word(1))); end.","1 1 -32768 65535\n");
    result("begin var b:=byte(1); var s:=shortint(-1); var n:=smallint(20); Inc(b,2); Dec(s,-2); Inc(n,-5); Writeln(b,' ',s,' ',n); Writeln(Ord(b),' ',Ord(s),' ',Ord(n)); end.","3 1 15\n3 1 15\n");
    result("begin Writeln(Succ(byte(254)),' ',Pred(byte(1)),' ',Succ(shortint(-128)),' ',Pred(shortint(127)),' ',Succ(smallint(32766)),' ',Pred(smallint(-32767))); end.","255 0 -127 126 32767 -32768\n");
    result("begin Writeln(byte('A'),' ',shortint(word(127)),' ',smallint(byte(255)),' ',byte(2147483648-2147483648)); end.","65 127 255 0\n");
    result("begin var a:=Arr(byte(1),shortint(-2)); Writeln(a[0],' ',a[1]); var b:=Arr(word(65535),smallint(-3)); Writeln(b[0],' ',b[1]); end.","1 -2\n65535 -3\n");
    result("type R=record b:byte; s:shortint; n:smallint; end; begin var r:R; r.b:=255; r.s:=-128; r.n:=-32768; var copy:=r; Dec(copy.b); Inc(copy.s); Inc(copy.n); Writeln(r.b,' ',r.s,' ',r.n,' ',copy.b,' ',copy.s,' ',copy.n); end.","255 -128 -32768 254 -127 -32767\n");
    result("procedure P(var b:byte; var s:shortint; var n:smallint); begin Inc(b); Dec(s); Inc(n); end; function F(b:byte):byte; begin Result:=Succ(b); end; begin var b:=byte(1); var s:=shortint(0); var n:=smallint(4); P(b,s,n); Writeln(b,' ',s,' ',n,' ',F(b)); end.","2 -1 5 3\n");
    result("uses Collections; begin var a:=new byte[2]; Writeln(a[0]); a[1]:=255; var l:=new List<shortint>; l.Add(-128); l.Add(127); Sort(l); Writeln(a[1],' ',l[0],' ',l[1]); var m:=new AssocArray<byte,smallint>; Writeln(m[byte(1)]); m[byte(1)]:=-32768; Writeln(m[byte(1)]); end.","0\n255 -128 127\n0\n-32768\n");
    result("uses Collections; begin var s:=new Stack<byte>; s.Push(255); s.Push(1); Writeln(s.ToString); var q:=new Queue<shortint>; q.Enqueue(-128); Writeln(q.Dequeue); var d:=new DynArray<smallint>(1); Writeln(d[0]); d[0]:=-32768; Writeln(d.ToString); end.","1 255 \n-128\n0\n-32768 \n");
    result("begin for var b:byte:=254 to 255 do Writeln(b); for var s:shortint:=-127 downto -128 do Writeln(s); for var n:smallint:=32766 to 32767 do Writeln(n); end.","254\n255\n-127\n-128\n32766\n32767\n");
    result("begin for var b:byte:=0 downto 0 do Writeln(b); for var s:shortint:=127 to 127 do Writeln(s); for var n:smallint:=-32768 downto -32768 do Writeln(n); end.","0\n127\n-32768\n");
    result("begin foreach var n:smallint in Arr(byte(2),byte(3)) do Write(n); foreach var n:integer in Arr(shortint(-1),shortint(1)) do Write(n); Writeln; var b:=byte(2); Writeln('X'*b,' ',b*'Y'); end.","23-11\nXX YY\n");
    result("begin var b:byte; var s:shortint; var n:smallint; Readln(b); Readln(s); Readln(n); Writeln(b,' ',s,' ',n); end.","255 -128 -32768\n","255\n-128\n-32768\n");
    for (const auto* source:{"begin var n:byte:=-1; end.","begin var n:byte:=256; end.",
        "begin var n:shortint:=-129; end.","begin var n:shortint:=128; end.",
        "begin var n:smallint:=-32769; end.","begin var n:smallint:=32768; end.",
        "begin var n:byte:=9223372036854775807; end."}) compile_error(source,"E_RANGE");
    for (const auto* source:{"begin var b:byte; var s:shortint:=b; end.","begin var s:shortint; var b:byte:=s; end.",
        "begin var i:integer:=1; var b:byte:=i; end.","procedure P(var n:integer); begin end; begin var b:byte; P(b); end.",
        "begin for var b:byte:=0 to 1 do Inc(b); end.","begin var a:=new byte[1]; a[0]:='X'; end."}) compile_error(source,"E_TYPE");
    for (const auto* source:{"begin Writeln(byte(-1)); end.","begin Writeln(byte(256)); end.",
        "begin Writeln(shortint(-129)); end.","begin Writeln(shortint(128)); end.",
        "begin Writeln(smallint(-32769)); end.","begin Writeln(smallint(32768)); end.",
        "begin Writeln(byte(word(65535))); end.","begin Writeln(byte(9223372036854775807)); end.",
        "begin Writeln(Succ(byte(255))); end.","begin Writeln(Pred(byte(0))); end.",
        "begin Writeln(Succ(shortint(127))); end.","begin Writeln(Pred(shortint(-128))); end.",
        "begin Writeln(Succ(smallint(32767))); end.","begin Writeln(Pred(smallint(-32768))); end.",
        "begin var b:byte:=255; Inc(b); end.","begin var b:byte; Dec(b); end.",
        "begin var s:shortint:=-128; Dec(s); end.","begin var s:shortint:=127; Inc(s); end.",
        "begin var n:smallint:=-32768; Dec(n); end.","begin var n:smallint:=32767; Inc(n); end.",
        "begin var b:=byte(1); Inc(b,2147483647); end."}) runtime_error(source,"E_OVERFLOW");
    runtime_error("begin Writeln(Abs(shortint(-128))); end.","E_OVERFLOW");
    runtime_error("begin Writeln(Abs(smallint(-32768))); end.","E_OVERFLOW");
    result("begin Writeln(Sqr(word(65535))); end.","4294836225\n");
    compile_error("uses FilesOperations; begin Writeln(FilesOperations.Sqr(word(1))); end.","E_NAME");
    runtime_error("begin var l:=new List<byte>; l.Add(1); foreach var b in l do Inc(l[0]); end.","E_MODIFIED");
    error([&]{(void)run("begin var b:byte; Readln(b); end.","256\n");},"E_INPUT");
    error([&]{(void)run("begin var s:shortint; Readln(s); end.","-129\n");},"E_INPUT");
    auto program=abc::compile("begin var b:=byte(1); var s:=shortint(2); var n:=smallint(3); var o:=Ord(b); var a:=Arr(b,s); end.");
    require(program.locals[0].type==abc::Type::byte && program.locals[1].type==abc::Type::shortint && program.locals[2].type==abc::Type::smallint && program.locals[3].type==abc::Type::byte,"Small integer types and Ord results remain statically distinct");
    require(program.types[0].element==abc::Type::smallint,"Array inference joins byte and shortint into smallint");
    program=abc::compile("begin var a:=Abs(byte(2)); var s:=Sqr(byte(2)); var m:=Min(shortint(1),shortint(2)); var w:=Max(word(1),word(2)); end.");
    require(program.locals[0].type==abc::Type::byte && program.locals[1].type==abc::Type::integer && program.locals[2].type==abc::Type::shortint && program.locals[3].type==abc::Type::word,"Small integer math overloads preserve declared source result types");
    program=abc::compile("begin var b:byte:=2; Inc(b); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::increment) instruction.type=abc::Type::shortint;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin Writeln(byte(2)+byte(3)); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::add) instruction.type=abc::Type::byte;
    error([&]{abc::verify(program);},"E_BYTECODE");
}

void characters() {
    result("begin var c:char; var w:word; Writeln(Ord(c),' ',w); c:='Я'; w:=Ord(c); Writeln(c,' ',w,' ',w+1); end.","0 0\nЯ 1071 1072\n");
    result("begin var c:='A'; Writeln(Ord(c),' ',Succ(c),' ',Pred(c),' ',Chr(90),' ',ChrUnicode(1071)); end.","65 B @ Z Я\n");
    result("begin Writeln(OrdUnicode(#55296),' ',Ord(#65535),' ',Ord(True),' ',Ord(False),' ',Ord(2147483648)); end.","55296 65535 1 0 2147483648\n");
    result("begin Writeln(#65+'B',' ',#0=#0,' ',#10<#13,' ',#65535>#0); Writeln('a'+'b',' ','a'+'bc',' ','ab'+'c',' ',nil+'x',' ','x'+nil); end.","AB True True True\nab abc abc x x\n");
    result("begin var w:word:=65535; Writeln(w,' ',Ord(w),' ',Pred(w),' ',word(12),' ',char(w)); end.","65535 65535 65534 12 ￿\n");
    result("begin var w:word:=65; var a:integer:=w; var b:int64:=w; var r:real:=w; Writeln(a,' ',b,' ',r,' ',Chr(w),' ',word('Я')); Writeln(-w,' ',w div 2,' ',Abs(w)); end.","65 65 65 A 1071\n-65 32 65\n");
    result("begin var c:='a'; Inc(c); Inc(c,2); Dec(c); Dec(c,-1); Writeln(c); Inc(c,-2); Writeln(c); var w:word:=4; Dec(w,3); Inc(w,2); Writeln(w); end.","d\nb\n3\n");
    result("function F(c:char):char; begin Result:=Succ(c); end; procedure P(var c:char); begin Inc(c); end; begin var c:='Я'; P(c); Writeln(F(c)); end.","б\n");
    result("type Pair=record c:char; w:word; end; begin var a:=new Pair[1]; a[0].c:='X'; a[0].w:=Ord('Y'); var b:=a[0]; Inc(b.c); Inc(b.w); Writeln(a[0].c,' ',a[0].w,' ',b.c,' ',b.w); end.","X 89 Y 90\n");
    result("uses Collections; begin var s:=new Stack<char>; s.Push('A'); s.Push('Я'); Writeln(s.ToString); Writeln(s.Pop,' ',s.Top); var m:=new AssocArray<char,word>; Writeln(m['x']); m['x']:=Ord('Z'); Writeln(m['x']); end.","Я A \nЯ A\n0\n90\n");
    result("begin var a:=Arr('z','a','Я'); Sort(a); Writeln(a[0],a[1],a[2]); var l:=new List<char>; l.Add('b'); l.Add('a'); Sort(l); Writeln(l.Contains('b'),' ',l[0]); end.","azЯ\nTrue a\n");
    result("begin var s:string:='Яx'; Writeln(s[1],' ',Ord(s[2])); var copy:=s; s[1]:='A'; Writeln(s,' ',copy); end.","Я 120\nAx Яx\n");
    result("type R=record s:string; end; begin var r:R; r.s:='ab'; r.s[2]:='Я'; var a:=new string[1]; a[0]:=r.s; a[0][1]:='X'; Writeln(r.s,' ',a[0]); end.","aЯ XЯ\n");
    result("begin var l:=new List<string>; l.Add('ab'); l[0][1]:='X'; Writeln(l[0]); end.","Xb\n");
    result("begin var s:='abcd'; var i:=0; foreach var c in s do begin Inc(i); s:='new'; if c='b' then continue; Write(c); if i=3 then break; end; Writeln(' ',s); end.","ac new\n");
    result("var calls:integer; function F:string; begin Inc(calls); Result:='аб'; end; begin foreach var c in F() do Write(c); Writeln(' ',calls); end.","аб 1\n");
    result("begin foreach var c:string in 'аб' do Writeln(c+'!'); foreach var c in '🌍' do Writeln(Ord(c)); end.","а!\nб!\n55356\n57101\n");
    result("begin var s:string; foreach var c in s do Write('bad'); var c:char; foreach c in 'ab' do Write(c); Writeln(c); end.","abb\n");
    result("begin for var c:='a' to 'c' do Write(c); Write(' '); for var c:='в' downto 'а' do Write(c); Writeln; for var c:=#65535 to #65535 do Writeln(Ord(c)); for var c:=#0 downto #0 do Writeln(Ord(c)); end.","abc вба\n65535\n0\n");
    result("begin for var w:word:=65534 to 65535 do Writeln(w); for var w:word:=0 downto 0 do Writeln(w); end.","65534\n65535\n0\n");
    result("begin var c:char; Readln(c); Writeln(c); var w:word; Readln(w); Writeln(w); end."," \n65535\n"," word\n65535\n");
    for (const auto* source:{"begin var c:char:=12; end.","begin var c:char:='ab'; end.",
        "begin var c:='a'; c:='ab'; end.","begin var c:char; c:=nil; end.",
        "begin var c:='a'; Writeln(c div 2); end.","begin var s:='ab'; s[1]:='XY'; end.",
        "begin var s:='ab'; s[1]:=65; end.","begin foreach var c in 'ab' do c:='x'; end.",
        "begin for var c:='a' to 'b' do Inc(c); end.","begin foreach var s in Arr('ab') do s[1]:='x'; end.",
        "procedure P(var c:char); begin end; begin var s:='ab'; P(s[1]); end."}) compile_error(source,"E_TYPE");
    for (const auto* source:{"begin Writeln(#65536); end.","begin Writeln(#99999999999999999999999); end.",
        "begin var w:word:=65536; end."}) compile_error(source,"E_RANGE");
    compile_error("begin Writeln(#); end.","E_SYNTAX");
    for (const auto* source:{"begin Writeln(Chr(-1)); end.","begin Writeln(Chr(65536)); end.","begin Writeln(word(65536)); end."}) runtime_error(source,"E_OVERFLOW");
    for (const auto* source:{"begin Writeln(Succ(#65535)); end.","begin Writeln(Pred(#0)); end.",
        "begin var c:=#65535; Inc(c); end.","begin var c:=#0; Dec(c); end.",
        "begin var c:='a'; Inc(c,2147483647); end.","begin var w:word; Dec(w); end.",
        "begin var w:word:=65535; Inc(w); end.","begin Writeln(Succ(word(65535))); end."}) runtime_error(source,"E_OVERFLOW");
    for (const auto* source:{"begin var s:='ab'; Writeln(s[0]); end.","begin var s:='ab'; s[3]:='X'; end.",
        "begin var s:='ab'; Writeln(s[-2147483648]); end."}) runtime_error(source,"E_BOUNDS");
    runtime_error("begin var s:string:=nil; Writeln(s[1]); end.","E_NIL");
    runtime_error("begin var s:string:=nil; s[1]:='X'; end.","E_NIL");
    runtime_error("begin var s:string:=nil; foreach var c in s do Write(c); end.","E_NIL");
    runtime_error("begin var l:=new List<string>; l.Add('ab'); foreach var s in l do l[0][1]:='X'; end.","E_MODIFIED");
    auto program=abc::compile("begin var c:='x'; var w:=Ord(c); end.");
    require(program.locals[0].type==abc::Type::character && program.locals[1].type==abc::Type::word,"Character and Ord result types are statically known");
    program=abc::compile("begin var s:='ab'; s[1]:='X'; end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::set_character) instruction.type=abc::Type::integer;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin Writeln('ab'[1]); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::get_index) instruction.operand=2;
    error([&]{abc::verify(program);},"E_BYTECODE");
    try { (void)run("begin\nvar c:=#65535;\nInc(c);\nend."); require(false,"Expected character overflow"); }
    catch (const abc::Error& caught) { require(caught.code=="E_OVERFLOW" && caught.location.line==3 && !caught.russian.empty(),"Character overflow retains source location and both languages"); }
    result("begin Writeln('A'#66'Я'); Writeln(('a'#0'b').Length,' ',Ord(('a'#0'b')[2])); Writeln(#55356#57101); end.","ABЯ\n3 0\n🌍\n");
    result("begin var s:=#65''; s:='abc'; Writeln(s.Length,' ',''.Length,' ',('a'+'b').Length); end.","3 0 2\n");
    result("begin Writeln(StringOfChar('Я',3),' ',StringOfChar(#0,2).Length); Writeln('ab'*3,' ',3*'Я',' ',('ab'*0).Length,' ',('a'*(-1)).Length); end.","ЯЯЯ 2\nababab ЯЯЯ 0 0\n");
    result("begin var s:string:=nil; Writeln((s*2147483647).Length,' ',(''*2147483647).Length,' ',('a'*(-2147483648)).Length); end.","0 0 0\n");
    result("var calls:string; function S:string; begin calls:=calls+'S'; Result:='x'; end; function N:integer; begin calls:=calls+'N'; Result:=2; end; begin Writeln(S()*N(),' ',calls); calls:=''; Writeln(N()*S(),' ',calls); end.","xx SN\nxx NS\n");
    result("begin Writeln('7'.ToDigit,' ','0'.ToDigit(),' ',ToDigit('9')); end.","7 0 9\n");
    result("begin var n:word:=3; Writeln('a'*n,' ',n*'b'); end.","aaa bbb\n");
    runtime_error("begin Writeln(StringOfChar('X',-1)); end.","E_RANGE");
    runtime_error("begin Writeln(StringOfChar('X',1048577)); end.","E_LIMIT");
    runtime_error("begin Writeln('ab'*2147483647); end.","E_LIMIT");
    runtime_error("begin Writeln(2147483647*'X'); end.","E_LIMIT");
    runtime_error("begin var s:string:=nil; Writeln(s.Length); end.","E_NIL");
    runtime_error("begin Writeln('Я'.ToDigit); end.","E_FORMAT");
    runtime_error("begin Writeln('١'.ToDigit); end.","E_FORMAT");
    compile_error("begin Writeln(StringOfChar('ab',2)); end.","E_TYPE");
    compile_error("begin Writeln('a'*2.0); end.","E_TYPE");
    compile_error("begin Writeln('7'.ToDigit(1)); end.","E_TYPE");
    compile_error("begin Writeln('abc'.Length()); end.","E_TYPE");
    program=abc::compile("begin var text:='abc'; foreach var c in text do Write(c); end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::iteration_check) instruction.type=abc::Type::character;
    error([&]{abc::verify(program);},"E_BYTECODE");
    program=abc::compile("begin var text:='abc'; text[1]:='X'; end.");
    for (auto& instruction:program.code) if (instruction.op==abc::Op::set_character) instruction.operand=1;
    error([&]{abc::verify(program);},"E_BYTECODE");
    abc::ExecutionOptions limits; limits.instruction_limit=30;
    error([&]{(void)run("begin foreach var c in StringOfChar('a',100) do continue; end.","",limits);},"E_LIMIT");
}
} // namespace

int main() {
    native_locale_configuration();
    native_slice_helpers();
    native_safe_formatting();
    language();
    enumerations(); comparable_ranges(); compound_assignments(); array_operator_library(); membership_library(); hash_set_library(); hash_set_extra_library(); hash_set_factories_library(); ordinal_ranges_library(); real_intervals_and_range_random(); random_sequences_library(); new_set_library(); set_literal_library(); print_extensions_library(); include_exclude_library();
    structured_loops();
    foreach_loops();
    characters();
    small_integers();
    unsigned_integers();
    random_library();
    extended_math();
    array_output();
    bitwise_operations();
    console_input();
    console_functions(); console_tuple_functions(); directory_sequence_library(); file_name_library(); system_environment_library(); termination_library(); builtin_callable_library(); native_type_names();
    console_unicode_output();
    rectangular_arrays();
    array_initializers_language();
    constants_language();
    sequence_zip_library();
    sequence_prefix_predicates_library();
    bilingual_source_diagnostics();
    named_callable_values();
    short_callable_types();
    library_callable_values();
    lambda_language();
    generators_library();
    cartesian_library();
    combinatorics_library();
    array_views_library();
    matrix_lines_library();
    array_operations_library();
    collection_callbacks_library();
    matrix_slices_library();
    matrix_construction_library();
    conditional_expressions_language();
    collection_replace_and_copy();
    list_search_and_ranges();
    list_bulk_ranges();
    sequence_text_and_flatten();
    countries_library();
    timing_library();
    list_capacity_library();
    list_factories_library();
    explicit_list_types_language();
    list_copy_to_library();
    native_class_fields_language();
    native_class_methods_language();
    native_class_properties_language();
    native_class_constructors_language();
    native_external_class_methods_language();
    native_class_field_initializers_language();
    native_short_routine_bodies_language();
    unicode_file_decoding();
    windows1251_standard_functions();
    native_text_encoding_codecs();
    incremental_text_decoding();
    typed_encoding_language();
    default_encoding_language();
    native_sequence_disposal();
    escaped_identifiers_language();
    structural_output();
    try_console_read();
    string_conversions();
    string_cursor_input();
    string_arrays();
    school_library();
    school_truth_table_print();
    school_truth_tables();
    string_value_methods();
    school_ip_classes();
    lazy_ip_sequences();
    collection_sequence_views();
    school_big_integer_library();
    school_fold_library();
    unicode_identifiers_and_school_aliases();
    unicode_character_library();
    tuple_library();
    school_minmax_library();
    big_integer_library();
    school_text_library();
    school_swap_substrings();
    regex_search_library();
    sequence_to_list_library();
    sequence_queries_library();
    sequence_single_library();
    sequence_factories_library();
    sequence_ranges_library();
    stepped_ranges_library();
    big_ranges_library();
    partition_points_library();
    real_ranges_library();
    numeric_aggregates_library();
    partial_sums_library();
    sequence_slices_library();
    sequence_concat_library();
    string_sequence_library();
    sequence_tools_library();
    sequence_callbacks_library();
    sequence_predicate_library();
    sequence_flatmap_library();
    const_out_parameters_language();
    params_parameters_language();
    assertion_library();
    default_arguments_language();
    school_factor_library();
    sequence_mutations();
    arithmetic();
    verifier();
    bilingual_diagnostics();
    standard_library();
    library_bytecode();
    text_library();
    mutable_strings();
    nullable_strings();
    language_foundations();
    case_statements();
    short_string_helpers();
    short_string_types();
    typed_pointers();
    boxed_object_values();
    global_routine_overloads();
    integral_set_relations();
    subrange_types();
    aggregate_semantics();
    ini_files(); file_library();
    file_extensions();
    text_files();
    text_file_changes();
    endpoint_collections();
    buffer_collections();
    association_collections();
    linked_collections();
    single_nodes();
    std::cout << (checks - failures) << '/' << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
