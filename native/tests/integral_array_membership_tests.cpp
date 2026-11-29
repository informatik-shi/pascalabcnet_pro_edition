#include "abc/core.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code,std::size_t line=0){try{action();check(false,"Expected membership error");}catch(const abc::Error& e){check(e.code==code && !e.russian.empty() && (!line || e.location.line==line),"Wrong membership error, language or location");}}
std::string run(std::string_view source,const abc::ExecutionOptions& options={}){auto p=abc::compile(source);std::istringstream input;std::ostringstream output;abc::execute(p,input,output,options);return output.str();}
}
int main(){
    check(run("begin var absent:array of byte:=nil;Writeln(int64(-1) in absent,'|',int64(256) in absent);end.")=="False|False\n","Out-of-range membership must return before accessing a nil array");
    error([]{run("begin\nvar absent:array of byte:=nil;\nWriteln(int64(1) in absent);end.");},"E_ARGUMENT",3);
    error([]{abc::compile("begin var n:uint64:=uint64.MaxValue;var a:=Arr(shortint(-1));Writeln(n in a);end.");},"E_TYPE");
    check(run("begin var n:uint64:=uint64.MaxValue;Writeln(n in Arr(n));end.")=="True\n","Exact UInt64 generic membership must remain available");
    for(int mode=0;mode<2;++mode){abc::ExecutionOptions options;int polls=0;if(mode==0)options.instruction_limit=300;else options.cancelled=[&]{return ++polls>3;};error([&]{run("begin var a:=new byte[2000];Writeln(int64(1) in a);end.",options);},mode ? "E_CANCELLED" : "E_LIMIT");}
    auto damaged=abc::compile("begin var unused:=new string[1];var a:=new byte[1];Writeln(int64(1) in a);end.");
    abc::Type wrong=abc::Type::invalid;for(std::size_t i=0;i<damaged.types.size();++i)if(damaged.types[i].kind==abc::CompoundKind::array && damaged.types[i].element==abc::Type::string)wrong=static_cast<abc::Type>(64+i);
    bool changed=false;for(auto& instruction:damaged.code)if(instruction.op==abc::Op::compound_call){instruction.type=wrong;changed=true;break;}
    check(changed && wrong!=abc::Type::invalid,"Missing closed array membership operation");error([&]{abc::verify(damaged);},"E_BYTECODE");
    if(!failures)std::cout<<"Integral array membership range checks, nil diagnostics, UInt64 typing and execution controls checked\n";
    return failures ? 1 : 0;
}