#include "abc/core.hpp"
#include "../src/binary_factories.hpp"
#include <filesystem>
#include <iostream>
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
    for(const auto source:{"begin var f:=CreateFile('name');end.",
        "begin var f:=CreateFile&<integer,real>('name');end.",
        "begin var f:=CreateFileInteger('name',Encoding.ASCII);end.",
        "begin var create:string->file of integer:=CreateFileInteger;end.",
        "type A=array[1..2] of integer;begin var f:=CreateFile&<A>('name');end.",
        "type S=string[5];begin var f:=CreateFile&<S>('name');end."})
        error([&]{(void)abc::compile(source);},"E_TYPE");
    {
        auto program=abc::compile("type A=array[1..2] of integer;R=record data:A;end;"
            "function InputName:string;begin Writeln('filename');Result:='typed-factory-refused.bin';end;"
            "begin var data:=CreateFile&<R>(InputName,Encoding.UTF8);end.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_ARGUMENT");
        check(output.str()=="filename\n","Filename must be evaluated before the reference-type check");
        check(!std::filesystem::exists("typed-factory-refused.bin"),"Reference-type rejection must precede file creation");
        std::error_code ignored;std::filesystem::remove("typed-factory-refused.bin",ignored);
    }
    {
        auto program=abc::compile("begin var data:=CreateFile&<integer>('typed-factory-codec.bin',Encoding.UTF8);end.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_IO");
        check(!std::filesystem::exists("typed-factory-codec.bin"),"Unsupported encoding must be rejected before opening the typed file");
        std::error_code ignored;std::filesystem::remove("typed-factory-codec.bin",ignored);
    }
    {
        auto program=abc::compile("begin var raw:file;var data:=CreateFile&<integer>('unused');end.");
        abc::Type raw=abc::Type::invalid;
        for(std::size_t i=0;i<program.types.size();++i)if(program.types[i].kind==abc::CompoundKind::binary_file
            && program.types[i].element==abc::Type::invalid)raw=static_cast<abc::Type>(64+i);
        bool forged=false;
        for(auto& routine:program.routines)for(auto& instruction:routine.code)
            if(instruction.op==abc::Op::encoding_call
                && (instruction.operand&255U)==static_cast<unsigned>(abc::BinaryFactoryMethod::create_typed)){
                instruction.type=raw;forged=true;
            }
        check(forged && raw!=abc::Type::invalid,"Missing typed constructor metadata");
        error([&]{abc::verify(program);},"E_BYTECODE");
    }
    if(!failures)std::cout<<"Typed factory arguments, source restrictions, reference/encoding order and bytecode checks passed\n";
    return failures ? 1 : 0;
}
