#include "abc/core.hpp"
#include "../src/binary_file.hpp"
#include <filesystem>
#include <iostream>
#include <sstream>

namespace {
int failures=0;
void check(bool condition,const char* message){if(!condition){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view expected,int line=0){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& caught){
        if(caught.code!=expected || caught.russian.empty()){
            check(false,"Wrong error or missing Russian diagnostic");
            std::cerr<<"Expected "<<expected<<", got "<<caught.code<<": "<<caught.what()<<'\n';
        }
        if(line)check(caught.location.line==line,"WriteElements must report its current call site");
    }
}
void remove(std::string_view name){std::error_code ignored;std::filesystem::remove(std::string(name),ignored);}
}
int main(){
    for(const auto source:{"begin WriteElements('name');end.",
        "begin WriteElements(12,Seq(1,2));end.",
        "begin WriteElements&<integer,real>('name',Seq(1,2));end.",
        "begin WriteElements&<real>('name',Seq(1,2));end.",
        "type A=array[1..2] of integer;begin WriteElements&<A>('name',Seq&<A>());end.",
        "begin var writer:procedure(fname:string;values:sequence of integer):=WriteElements;end."})
        error([&]{(void)abc::compile(source);},"E_TYPE");
    {
        auto program=abc::compile("type A=array[1..2] of integer;R=record data:A;end;"
            "function Visit(value:R):R;begin Writeln('visit');Result:=value;end;"
            "function Name:string;begin Writeln('filename');Result:='write-elements-refused.bin';end;"
            "begin var row:R;WriteElements(Name,Seq(row).Select(Visit));end.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_ARGUMENT");
        check(output.str()=="filename\n","Reference check must follow argument evaluation and precede enumeration");
        check(!std::filesystem::exists("write-elements-refused.bin"),"Reference-type refusal must precede file creation");
        remove("write-elements-refused.bin");
    }
    {
        auto program=abc::compile("begin\nWriteElements('write-elements-first.bin',Seq(1));\nvar missing:sequence of integer:=nil;\nWriteElements('write-elements-nil.bin',missing);\nend.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_NIL",4);
        check(std::filesystem::exists("write-elements-nil.bin"),"Nil sequence error must follow file creation");
        check(std::filesystem::file_size("write-elements-first.bin")==4,"First invocation must finish before a later failure");
        remove("write-elements-first.bin");remove("write-elements-nil.bin");
    }
    {
        auto program=abc::compile("begin WriteElements('write-elements-metadata.bin',Seq(1,2));end.");
        std::size_t helpers=0;bool forged=false;
        for(auto& routine:program.routines)if(routine.name.starts_with("$stdlib.writeelements_")){
            ++helpers;
            for(auto& instruction:routine.code)if(instruction.op==abc::Op::encoding_call
                && (instruction.operand&255U)==static_cast<unsigned>(abc::BinaryMethod::write_one)){
                instruction.operand=static_cast<unsigned>(abc::BinaryMethod::write_one)|(static_cast<std::size_t>(abc::Type::real)<<8U);forged=true;
            }
        }
        check(helpers==1 && forged,"Missing typed WriteElements adapter");
        error([&]{abc::verify(program);},"E_BYTECODE");
    }
    if(!failures)std::cout<<"WriteElements type inference, reference/nil ordering, cached call sites and bytecode checks passed\n";
    return failures ? 1 : 0;
}
