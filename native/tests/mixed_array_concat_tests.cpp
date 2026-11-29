#include "abc/core.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code,std::size_t line=0){
    try{action();check(false,"Expected mixed array error");}
    catch(const abc::Error& e){check(e.code==code && !e.russian.empty() && (!line || e.location.line==line),"Wrong mixed array error, language or location");}
}
std::string run(std::string_view source,const abc::ExecutionOptions& options={}){
    auto p=abc::compile(source);std::istringstream input;std::ostringstream output;abc::execute(p,input,output,options);return output.str();
}
}
int main(){
    error([]{abc::compile("begin Writeln(Arr(byte(1))+Arr(word(2)));end.");},"E_TYPE");
    for(const auto source:{
        "begin\nvar a:array of byte:=nil;Writeln(a+Arr(1));end.",
        "begin\nvar a:array of integer:=nil;Writeln(Arr(byte(1))+a);end.",
        "begin\nvar a:array of int64:=nil;Writeln(Arr(1)+a);end.",
        "begin\nvar a:array of uint64:=nil;Writeln(a+Arr(1));end.",
        "begin\nvar a:array of integer:=nil;Writeln(a+Arr(uint64(1)));end."})
        error([&]{run(source);},"E_ARGUMENT",2);
    for(const auto source:{"begin var absent:array of uint64:=nil;Writeln(absent+Arr(-1));end.",
        "begin var absent:array of uint64:=nil;Writeln(Arr(-1)+absent);end."}){
        try{run(source);check(false,"Expected unsigned array range error");}
        catch(const abc::Error& e){check(e.code=="E_ARGUMENT" && std::string_view(e.what()).find("range")!=std::string_view::npos
            && !e.russian.empty(),"Unsigned validation must precede nil checking");}
    }
    for(int mode=0;mode<2;++mode){abc::ExecutionOptions options;int polls=0;
        if(mode==0)options.instruction_limit=300;else options.cancelled=[&]{return ++polls>3;};
        error([&]{run("begin var a:=new byte[2000];Writeln((a+Arr(1)).Length);end.",options);},mode ? "E_CANCELLED" : "E_LIMIT");
    }
    const auto original=abc::compile("begin var unused:=new string[1];var a:=Arr(byte(1));Writeln(a+Arr(2));end.");
    for(int mode=0;mode<3;++mode){auto damaged=original;bool changed=false;
        for(auto& instruction:damaged.code)if(instruction.op==abc::Op::compound_call){
            if(mode==0)instruction.operand=static_cast<std::size_t>(abc::CompoundMethod::array_concat_integer_byte);
            if(mode==1)instruction.operand=static_cast<std::size_t>(abc::CompoundMethod::array_concat_integer_uint64)+1;
            if(mode==2)for(std::size_t i=0;i<damaged.types.size();++i)if(damaged.types[i].kind==abc::CompoundKind::array && damaged.types[i].element==abc::Type::string)instruction.type=static_cast<abc::Type>(64+i);
            changed=true;break;
        }
        check(changed,"Missing statically typed mixed array operation");error([&]{abc::verify(damaged);},"E_BYTECODE");
    }
    if(!failures)std::cout<<"Mixed array concatenation nil/range order, execution controls and closed metadata checked\n";
    return failures ? 1 : 0;
}
