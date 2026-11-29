#include "abc/core.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code){
 try{action();check(false,"Expected an error");}
 catch(const abc::Error& failure){check(failure.code==code && !failure.russian.empty(),"Wrong or untranslated diagnostic");}
}
}
int main(){
 for(const auto source:{"begin Single.IsNaN();end.","begin Double.IsInfinity(1,2);end.",
   "begin Writeln(Single.IsNaN('bad'));end.","begin var test:real->boolean:=Single.IsNaN;end.",
   "begin var test:single->integer:=Single.IsNaN;end."})
   error([&]{abc::compile(source);},"E_TYPE");
 auto program=abc::compile("uses System;var calls:integer;function Next:single;begin calls+=1;Result:=Single.NaN;end;begin var test:single->boolean:=System.Single.IsNaN;Writeln(test(Next()),'|',calls);end.");
 std::istringstream in;std::ostringstream out;abc::execute(program,in,out);
 check(out.str()=="True|1\n","Predicate arguments must be evaluated exactly once");
 auto damaged=program;bool changed=false;
 for(auto& routine:damaged.routines)if(routine.name.find("$stdlib.floating_")==0){
   for(auto& instruction:routine.code)if(instruction.op==abc::Op::load && instruction.type==abc::Type::single){instruction.type=abc::Type::real;changed=true;break;}
   if(changed)break;
 }
 check(changed,"Missing verified native predicate helper");
 error([&]{abc::verify(damaged);},"E_BYTECODE");
 abc::ExecutionOptions options;options.instruction_limit=0;
 error([&]{std::istringstream input;std::ostringstream output;abc::execute(program,input,output,options);},"E_LIMIT");
 options={};options.cancelled=[] {return true;};
 error([&]{std::istringstream input;std::ostringstream output;abc::execute(program,input,output,options);},"E_CANCELLED");
 if(!failures)std::cout<<"Typed floating predicate values, one-time arguments, bytecode and quotas passed\n";
 return failures ? 1 : 0;
}