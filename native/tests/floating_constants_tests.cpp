#include "abc/core.hpp"
#include <bit>
#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>

namespace {
int failures=0;
void check(bool condition,const char* message){if(!condition){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view expected){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& caught){check(caught.code==expected && !caught.russian.empty(),"Wrong error or missing Russian diagnostic");}
}
}
int main(){
    const auto program=abc::compile(
        "uses System;type S=single;D=real;const n=S.NaN;"
        "begin var small:=n;var wide:=D.NaN;"
        "var sp:=System.Single.PositiveInfinity;var sn:=Single.NegativeInfinity;"
        "var dp:=Double.PositiveInfinity;var dn:=System.Double.NegativeInfinity;"
        "var se:=S.Epsilon;var de:=D.Epsilon;end.");
    check(program.locals.size()>=8,"Missing floating locals");
    bool singleNaN=false,doubleNaN=false,singlePositive=false,singleNegative=false;
    bool doublePositive=false,doubleNegative=false,singleEpsilon=false,doubleEpsilon=false;
    for(const auto& constant:program.constants){
        if(const auto* value=std::get_if<float>(&constant)){
            singleNaN|=std::bit_cast<std::uint32_t>(*value)==0xffc00000U;
            singlePositive|=*value==std::numeric_limits<float>::infinity();
            singleNegative|=*value==-std::numeric_limits<float>::infinity();
            singleEpsilon|=*value==std::numeric_limits<float>::denorm_min();
        }
        if(const auto* value=std::get_if<double>(&constant)){
            doubleNaN|=std::bit_cast<std::uint64_t>(*value)==0xfff8000000000000ULL;
            doublePositive|=*value==std::numeric_limits<double>::infinity();
            doubleNegative|=*value==-std::numeric_limits<double>::infinity();
            doubleEpsilon|=*value==std::numeric_limits<double>::denorm_min();
        }
    }
    check(singleNaN && doubleNaN,"NaN constants must preserve exact original Framework bits");
    check(singlePositive && singleNegative && doublePositive && doubleNegative,"Missing typed infinities");
    check(singleEpsilon && doubleEpsilon,"Epsilon must be the smallest positive subnormal");
    abc::verify(program);
    auto damaged=program;
    for(auto& value:damaged.constants)if(std::holds_alternative<float>(value)){value=0.0;break;}
    error([&]{abc::verify(damaged);},"E_BYTECODE");
    for(const auto source:{"begin Single.NaN();end.","begin Double.PositiveInfinity();end.",
        "begin Single.NaN:=1;end.","begin real.MaxValue:=0;end.",
        "procedure P(var x:single);begin end;begin P(Single.NaN);end."})
        error([&]{abc::compile(source);},"E_TYPE");
    // A value with the same spelling as a type/namespace keeps ordinary member binding.
    const auto shadow=abc::compile("type R=record NaN:integer;end;begin var single:R;var system:R;single.NaN:=7;system.NaN:=8;Writeln(single.NaN,'|',system.NaN);end.");
    std::istringstream in;std::ostringstream out;abc::execute(shadow,in,out);
    check(out.str()=="7|8\n","Floating constants must not capture shadowed value names");
    if(!failures)std::cout<<"Exact floating constants, readonly/type checks, aliases and shadowing passed\n";
    return failures ? 1 : 0;
}
