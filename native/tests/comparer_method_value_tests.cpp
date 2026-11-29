#include "abc/core.hpp"
#include <iostream>
#include <sstream>

namespace {
int failures=0;
void check(bool condition,const char* message){if(!condition){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view expected,int line=0){
    try{action();check(false,"Expected an error");}
    catch(const abc::Error& caught){
        if(caught.code!=expected || caught.russian.empty()){
            check(false,"Wrong error or missing Russian diagnostic");std::cerr<<caught.code<<": "<<caught.what()<<'\n';
        }
        if(line)check(caught.location.line==line,"Comparer delegate error must report its binding/call site");
    }
}
}
int main(){
    const std::string prefix="uses System,System.Collections.Generic;";
    for(const auto source:{"begin var value:=EqualityComparer&<integer>.Default;var hash:integer->boolean:=value.GetHashCode;end.",
        "begin var value:=EqualityComparer&<integer>.Default;var same:integer->boolean:=value.Equals;end.",
        "begin var value:=Comparer&<integer>.Default;var compare:function(first,second:real):integer:=value.Compare;end."})
        error([&]{(void)abc::compile(prefix+source);},"E_TYPE");
    for(const auto source:{"begin\nvar value:EqualityComparer<integer>:=nil;\nvar hash:integer->integer:=value.GetHashCode;end.",
        "begin\nvar value:IEqualityComparer<integer>:=nil;\nvar hash:integer->integer:=value.GetHashCode;end.",
        "begin\nvar value:IComparer<integer>:=nil;\nvar compare:function(first,second:integer):integer:=value.Compare;end."}){
        auto program=abc::compile(prefix+source);std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_NIL",3);
    }
    {
        auto program=abc::compile(prefix+"begin var value:=EqualityComparer&<integer>.Default;var hash:integer->integer:=value.GetHashCode;Writeln(hash(1));end.");
        bool forged=false;
        for(auto& instruction:program.code)if(instruction.op==abc::Op::require_method_target){instruction.operand=0;forged=true;}
        check(forged,"Missing virtual comparer binding guard");error([&]{abc::verify(program);},"E_BYTECODE");
    }
    {
        auto program=abc::compile(prefix+"function Make:integer->integer;begin var value:=EqualityComparer&<integer>.Default;Result:=value.GetHashCode;end;begin var saved:=Make;Writeln(saved(17));end.");
        std::istringstream input;std::ostringstream output;abc::execute(program,input,output);
        check(output.str()=="17\n","Returned comparer method must retain its captured receiver");
        bool forged=false;
        for(auto& routine:program.routines)for(auto& instruction:routine.code)if(instruction.op==abc::Op::interface_call){instruction.operand=1000;forged=true;}
        check(forged,"Missing typed comparer interface call");error([&]{abc::verify(program);},"E_BYTECODE");
    }
    {
        auto program=abc::compile(prefix+"begin\nvar value:=Comparer&<Object>.Default;\nvar saved:function(first,second:Object):integer:=value.Compare;\nWriteln(saved(Object(1),Object('text')));\nend.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output);},"E_COMPARE",4);
    }
    if(!failures)std::cout<<"Comparer method signatures, nil virtual binding, escaping captures and bytecode guards passed\n";
    return failures ? 1 : 0;
}
