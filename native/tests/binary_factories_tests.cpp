#include "abc/core.hpp"
#include "../src/binary_factories.hpp"
#include "../src/files.hpp"
#include "../src/runtime_values.hpp"
#include <array>
#include <filesystem>
#include <iostream>
#include <limits>
#include <sstream>

namespace {
int failures=0;
void check(bool condition,const char* message){if(!condition){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view expected,int line=0){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& caught){
        check(caught.code==expected && !caught.russian.empty(),"Wrong error or missing Russian diagnostic");
        if(line)check(caught.location.line==line,"Factory error must report the current call site");
    }
}
}
int main(){
    for(const auto source:{"begin var value:=CreateBinary(1);end.",
        "begin var value:=OpenBinary('name','wrong codec');end.",
        "begin var value:=CreateBinary('name',Encoding.UTF8,1);end.",
        "begin var create:integer->file:=CreateBinary;end.",
        "begin var create:string->integer:=CreateBinary;end."})
        error([&]{(void)abc::compile(source);},"E_TYPE");
    {
        auto program=abc::compile("begin\nvar writer:=CreateBinary('binary-factory-cache.bin');writer.Close;\n"
            "var first:=OpenBinary('binary-factory-cache.bin');first.Close;\n"
            "var second:=OpenBinary('binary-factory-missing-directory/data.bin');\nend.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_IO",4);
        std::error_code removed;std::filesystem::remove("binary-factory-cache.bin",removed);
        check(!removed,"Failed to remove the generated factory file");
    }
    auto program=abc::compile("begin var typed:file of integer;var writer:=CreateBinary('unused');end.");
    abc::Type owner=abc::Type::invalid,typed=abc::Type::invalid;std::size_t operation=0;
    for(std::size_t i=0;i<program.types.size();++i)if(program.types[i].kind==abc::CompoundKind::binary_file
        && program.types[i].element==abc::Type::integer)typed=static_cast<abc::Type>(64+i);
    for(const auto& routine:program.routines)for(const auto& instruction:routine.code)
        if(instruction.op==abc::Op::encoding_call && abc::binary_factory_method(static_cast<abc::BinaryMethod>(instruction.operand&255U))){
            owner=instruction.type;operation=instruction.operand;
        }
    check(owner!=abc::Type::invalid && typed!=abc::Type::invalid,"Missing closed factory/file metadata");
    if(owner==abc::Type::invalid || typed==abc::Type::invalid)return 1;
    {
        abc::Values exhausted{program,0};abc::FileContext files;
        const std::array<abc::Value,1> arguments{std::u16string(u"native-factory-not-created.bin")};
        error([&]{(void)abc::binary_invoke(exhausted,files,owner,operation,arguments);},"E_LIMIT");
    }
    for(const bool bad_owner:{false,true}){
        auto invalid=program;bool forged=false;
        for(auto& routine:invalid.routines)for(auto& instruction:routine.code)
            if(instruction.op==abc::Op::encoding_call && abc::binary_factory_method(static_cast<abc::BinaryMethod>(instruction.operand&255U))){
                if(bad_owner)instruction.type=typed;
                else instruction.operand|=std::numeric_limits<std::size_t>::max()&~std::size_t{255};
                forged=true;
            }
        check(forged,"Missing factory instruction to forge");
        error([&]{abc::verify(invalid);},"E_BYTECODE");
    }
    if(!failures)std::cout<<"Binary factory signatures, call sites, allocation and bytecode checks passed\n";
    return failures ? 1 : 0;
}
