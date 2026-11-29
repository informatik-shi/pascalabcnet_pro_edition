#include "abc/core.hpp"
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
    for(const auto source:{"begin var data:file;var items:=data.ReadElements;end.",
        "begin var data:file of integer;var items:=data.Elements(1);end."})
        error([&]{(void)abc::compile(source);},"E_TYPE");
    {
        auto program=abc::compile("begin var data:=CreateFileInteger('typed-elements-closed.bin');data.Close;"
            "var items:=data.ReadElements;Writeln('created');var iterator:=items.GetEnumerator;Writeln('enumerator');iterator.MoveNext;end.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_IO");
        check(output.str()=="created\nenumerator\n","Closed-file failure must be deferred until MoveNext");
        std::error_code removed;std::filesystem::remove("typed-elements-closed.bin",removed);
        check(!removed,"Failed to remove the generated closed file");
    }
    {
        auto program=abc::compile("begin var data:file of integer;var items:=data.ReadElements;end.");
        bool forged=false;
        for(auto& instruction:program.code)if(instruction.op==abc::Op::generator){
            instruction.operand=(instruction.operand&~std::size_t{255})|static_cast<unsigned>(abc::GeneratorMethod::index_sequence);
            forged=true;break;
        }
        check(forged,"Missing lazy typed-file generator");
        error([&]{abc::verify(program);},"E_BYTECODE");
    }
    if(!failures)std::cout<<"Typed file element signatures, deferred errors and callback bytecode checks passed\n";
    return failures ? 1 : 0;
}
