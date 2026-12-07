#include "abc/core.hpp"
#include "../src/string_replace.hpp"
#include <array>
#include <iostream>
#include <sstream>

namespace {
int failures=0;
void check(bool value,const char* message){if(!value){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view code){
    try{action();check(false,"Expected Replace error");}
    catch(const abc::Error& failure){check(failure.code==code && !failure.russian.empty() && failure.russian!=failure.what(),"Replace diagnostic differs");}
}
std::u16string reference(std::u16string_view text,std::u16string_view old,std::u16string_view replacement){
    std::u16string result;std::size_t start=0;
    while(true){const auto found=text.find(old,start);if(found==text.npos){result+=text.substr(start);break;}
        result+=text.substr(start,found-start);result+=replacement;start=found+old.size();}
    return result;
}
}
int main(){
    for(const auto body:{"'abc'.Replace(1,2)","'abc'.Replace('a','b',1,2,3)",
        "var s:='abc';var f:(integer,integer)->string:=s.Replace",
        "var s:='abc';var f:(string,string)->integer:=s.Replace"})
        error([&]{(void)abc::compile("begin "+std::string(body)+";end.");},"E_TYPE");
    for(const auto& [body,code]:{std::pair{"var s:string:=nil;s.Replace('a','b')","E_NIL"},
        {"var s:='abc';s.Replace(nil,'b')","E_ARGUMENT"},{"'abc'.Replace('','b')","E_ARGUMENT"},
        {"var s:string:=nil;var f:(string,string)->string:=s.Replace","E_ARGUMENT"},
        {"var s:string:=nil;var f:(char,char)->string:=s.Replace","E_ARGUMENT"}}){
        const auto program=abc::compile("begin "+std::string(body)+";end.");std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},code);
    }
    {
        const auto empty=abc::compile("begin var s:='';s.Replace('X');end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(empty,input,output);},"E_ARGUMENT");
        for(const bool first_nil:{true,false}){
            const auto body=std::string("var calls:=0;function Make:string;begin Write('S');Inc(calls);if (calls=1)=")
                +(first_nil ? "true" : "false")+" then Result:=nil else Result:='abc';end;function Replacement:string;begin Write('R');Result:='x';end;begin Make().Replace(Replacement());end.";
            const auto program=abc::compile(body);std::ostringstream trace;
            error([&]{abc::execute(program,input,trace);},first_nil ? "E_NIL" : "E_ARGUMENT");
            check(trace.str()=="SSR","Unary Replace lost receiver or replacement evaluation");
        }
    }
    const auto ordered=abc::compile("function OldValue:string;begin Write('O');Result:='';end;function NewValue:string;begin Write('N');Result:='x';end;begin var s:string:=nil;s.Replace(OldValue(),NewValue());end.");
    std::istringstream input;std::ostringstream trace;error([&]{abc::execute(ordered,input,trace);},"E_NIL");check(trace.str()=="ON","Nil receiver skipped argument evaluation");
    const auto saved=abc::compile("var s:='abc';\nvar f:(string,string)->string:=s.Replace;\nbegin\n f(nil,'x');\nend.");
    error([&]{std::ostringstream output;try{abc::execute(saved,input,output);}catch(const abc::Error& failure){check(failure.location.line==4,"Saved Replace lost invocation site");throw;}},"E_ARGUMENT");
    std::vector<std::u16string> texts{u""};
    for(unsigned length=1;length<=7;++length)for(unsigned bits=0;bits<(1U<<length);++bits){
        std::u16string text;for(unsigned n=0;n<length;++n)text+=bits&(1U<<n) ? u'a' : u'b';texts.push_back(std::move(text));}
    for(const auto& text:texts)for(const auto old:{u"a",u"b",u"aa",u"ab",u"ba",u"bb",u"aba"})
        for(const auto replacement:{u"",u"X",u"aba"}){
            const std::array<abc::Value,3> args{text,std::u16string(old),std::u16string(replacement)};
            check(std::get<std::u16string>(abc::replace_framework_string(args,{},{}))==reference(text,old,replacement),"Replacement differs from independent small-string reference");
        }
    std::u16string adversarial(50000,u'a'),needle(25000,u'a');needle.back()=u'b';
    const std::array<abc::Value,3> linear{adversarial,needle,std::u16string(u"X")};
    abc::ExecutionOptions bounded;bounded.instruction_limit=300000;
    check(std::get<std::u16string>(abc::replace_framework_string(linear,{},bounded))==adversarial,"Adversarial replacement exceeded linear work");
    bounded.instruction_limit=16;error([&]{(void)abc::replace_framework_string(linear,{},bounded);},"E_LIMIT");
    bounded.instruction_limit=300000;bounded.cancelled=[] {return true;};error([&]{(void)abc::replace_framework_string(linear,{},bounded);},"E_CANCELLED");
    const std::array<abc::Value,3> growing{std::u16string(100000,u'a'),std::u16string(u"a"),std::u16string(u"01234567890")};
    error([&]{(void)abc::replace_framework_string(growing,{},{});},"E_LIMIT");
    if(failures)return 1;std::cout<<"String.Replace signatures, diagnostics, 5355 reference cases and linear work passed\n";return 0;
}
