#include "abc/core.hpp"
#include "../src/floating_parse.hpp"
#include "../src/number_format.hpp"
#include <bit>
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& failure){check(failure.code==code && !failure.russian.empty(),"Wrong or untranslated diagnostic");}
}
std::string run(std::string_view source){const auto p=abc::compile(source);std::istringstream in;std::ostringstream out;abc::execute(p,in,out);return out.str();}
}
int main(){
    for(const auto owner:{"Single","Double"}){
        error([&]{run("begin\nvar value:="+std::string(owner)+".Parse(nil);end.");},"E_ARGUMENT");
        error([&]{run("begin Writeln("+std::string(owner)+".Parse('bad'));end.");},"E_FORMAT");
        error([&]{run("begin Writeln("+std::string(owner)+".Parse('1e9999'));end.");},"E_OVERFLOW");
    }
    for(const auto source:{"begin Double.TryParse('1',single(0));end.",
        "begin var value:single;Double.TryParse('1',value);end.","begin Double.Parse();end.",
        "begin var parser:integer->real:=Double.Parse;end."})
        error([&]{abc::compile(source);},"E_TYPE");
    check(run("begin var small:single:=7;var wide:real:=7;Writeln(Single.TryParse('bad',small),'|',small,'|',Double.TryParse('bad',wide),'|',wide);end.")=="False|0|False|0\n",
        "Failed Framework TryParse must clear exact typed destinations");
    abc::NumberFormatSettings format;format.decimal=u",";format.group=u"_";format.nan=u"undefined";
    format.positive_infinity=u"up";format.negative_infinity=u"down";
    check(std::get<double>(abc::parse_framework_float(abc::Type::real,std::u16string(u"1_234,5"),format,{}))==1234.5,"Parser must use supplied number settings");
    const auto nan=abc::parse_framework_float(abc::Type::single,std::u16string(u"undefined"),format,{});
    check(std::bit_cast<std::uint32_t>(std::get<float>(nan))==0xffc00000U,"Parsed Single NaN must preserve original bits");
    check(!abc::try_framework_float(abc::Type::real,abc::NilString{},format,{}),"Nil TryParse must fail without throwing");
    auto damaged=abc::compile("begin var value:real;Double.TryParse('1',value);end.");bool changed=false;
    for(auto& instruction:damaged.code)if(instruction.op==abc::Op::ref_local){instruction.type=abc::Type::single;changed=true;break;}
    check(changed,"Missing parser reference instruction");error([&]{abc::verify(damaged);},"E_BYTECODE");
    try {run("begin\nvar parser:string->real:=Double.Parse;\nvar value:=parser('bad');end.");check(false,"Expected saved parser failure");}
    catch(const abc::Error& failure){check(failure.code=="E_FORMAT" && failure.location.line==3 && !failure.russian.empty(),"Saved parser must report the current external call site");}
    if(!failures)std::cout<<"Framework float parsing, errors, exact destinations, settings and bytecode checked\n";
    return failures ? 1 : 0;
}
