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
        check(caught.code==expected && !caught.russian.empty(),"Wrong error or missing Russian diagnostic");
        if(line)check(caught.location.line==line,"Cached file-read helper must report the current call site");
    }
}
}
int main(){
    for(const auto source:{"begin var data:file;var value:=data.Read2;end.",
        "begin var data:file of integer;var value:=data.Read3(1);end."})
        error([&]{(void)abc::compile(source);},"E_TYPE");
    const auto source="begin\nvar data:file of integer;\n"
        "AssignFile(data,'typed-read-fault.bin');Rewrite(data);Write(data,1,2,3);CloseFile(data);Reset(data);\n"
        "var first:=data.Read2;\nvar second:=data.Read2;\nend.";
    auto program=abc::compile(source);
    {
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_EOF",5);
        std::error_code removed;std::filesystem::remove("typed-read-fault.bin",removed);
        check(!removed,"Failed to clean up the generated file");
    }
    std::size_t helpers=0;bool forged=false;
    for(auto& routine:program.routines)if(routine.name.starts_with("$stdlib.file_read2_")){
        ++helpers;
        for(auto& instruction:routine.code)if(instruction.op==abc::Op::encoding_call
            && (instruction.operand&255U)==static_cast<unsigned>(abc::BinaryMethod::read_data)){
            instruction.operand=static_cast<unsigned>(abc::BinaryMethod::read_data)|(static_cast<std::size_t>(abc::Type::real)<<8U);
            forged=true;break;
        }
    }
    check(helpers==1 && forged,"Typed file Read2 must share one typed helper per file type");
    error([&]{abc::verify(program);},"E_BYTECODE");
    if(!failures)std::cout<<"Typed file read signatures, partial EOF, current call sites and bytecode checks passed\n";
    return failures ? 1 : 0;
}
