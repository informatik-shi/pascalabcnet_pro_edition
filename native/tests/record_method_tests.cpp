#include "abc/core.hpp"
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
namespace {
int checks=0,failures=0;
void check(bool ok,std::string_view label){++checks;if(!ok){++failures;if(failures<=20)std::cerr<<"FAIL "<<label<<'\n';}}
std::string run(std::string_view source,abc::ExecutionOptions options={}){std::istringstream in;std::ostringstream out;abc::execute(abc::compile(source),in,out,options);return out.str();}
void result(std::string_view source,std::string_view expected){try{const auto actual=run(source);check(actual==expected,std::string(source)+" -> "+actual);}catch(const std::exception& e){check(false,e.what());}}
template<class F>void error(F action,std::string_view code){try{action();check(false,"Expected "+std::string(code));}catch(const abc::Error& e){check(e.code==code&&!e.russian.empty()&&*e.what(),std::string(e.what())+" "+e.code);}}
std::vector<std::string> split(std::string_view text){std::vector<std::string> f;std::size_t n=0;for(;;){const auto end=text.find('\t',n);f.emplace_back(text.substr(n,end==text.npos?end:end-n));if(end==text.npos)return f;n=end+1;}}
std::string decode(std::string_view hex){if(hex=="-")return {};std::u16string value;for(std::size_t n=0;n<hex.size();n+=4)value.push_back(static_cast<char16_t>(std::stoul(std::string(hex.substr(n,4)),nullptr,16)));return abc::to_utf8(value);}
void reference(){
 const auto fixtures=std::filesystem::path(abc::from_utf8(__FILE__)).parent_path()/"fixtures";
 for(const auto stem:{"record-method","record-collection"}){
 std::ifstream source(fixtures/(std::string(stem)+"-program.pas"));check(bool(source),"Typed record method fixture exists");std::ostringstream text;text<<source.rdbuf();const auto p=abc::compile(text.str());
 std::ifstream data(fixtures/(std::string(stem)+"-reference.tsv"));check(bool(data),"Independent record method corpus exists");std::string row;int rows=0;
 while(std::getline(data,row)){if(!row.empty()&&row.back()=='\r')row.pop_back();if(row.empty()||row.front()=='#')continue;const auto f=split(row);if(f.size()!=6){check(false,"Malformed record method row");continue;}
  std::istringstream in(f[0]+" "+f[1]+" "+f[2]+" "+f[3]);std::ostringstream out;std::string code="ok";try{abc::execute(p,in,out);}catch(const abc::Error& e){code=e.code;check(!e.russian.empty()&&*e.what(),"Bilingual record method error");}
  check(code==f[5]&&out.str()==decode(f[4]),row+" actual "+code+" "+out.str());++rows;
 }check(rows==(std::string_view(stem)=="record-method"?1320:252),"All independent record method outcomes checked");
 }
}
void semantics(){
 result("type R=record x:integer;constructor(n:integer);begin x:=n;end;procedure Add(n:integer);begin x+=n;end;end;begin var r:=new R;Writeln(r.x);r.Add(3);Writeln(r.x);end.","0\n3\n");
 result("type R=record x:integer;function F(n:integer):integer;end;function R.F(n:integer):integer;begin x+=n;Result:=x;end;begin var r:R;Writeln(r.F(4),' ',r.x);end.","4 4\n");
 result("type R=record x:integer;function F:integer:=x+1;function F(n:integer):integer:=x+n;end;begin var r:R;Writeln(r.F,' ',r.F(5));end.","1 5\n");
 result("type R=record x:integer;constructor(n:integer);begin x:=n;end;procedure Replace(var n:integer);begin x:=10;n+=1;end;end;begin var r:=new R(2);r.Replace(r.x);Writeln(r.x);end.","11\n");
 result("begin var a:=Arr(1,2,3,4);System.Array.Reverse(a,1,2);Writeln(a);System.Array.Reverse(a);Writeln(a);end.","[1,3,2,4]\n[4,2,3,1]\n");
 result("type R=record x:integer;procedure Add(n:integer:=2);begin x+=n;end;procedure Many(params a:array of integer);begin foreach var n in a do x+=n;end;end;begin var r:R;r.Add;r.Many(1,3);Writeln(r.x);end.","6\n");
 for(const auto source:{"type R=record x:integer;procedure F(var n:integer);begin Inc(n);end;end;begin Write('bad');var r:R;r.F(1);end.","type R=record procedure F;begin Missing:=1;end;end;begin Write('bad');end.","type I=interface function F:integer;end;R=record(I)private function F:integer:=1;end;begin Write('bad');end.","type R=record x:integer;function F:integer->integer:=n->n+x;end;begin Write('bad');end."}){
  std::istringstream in;std::ostringstream out;try{abc::execute(abc::compile(source),in,out);check(false,"Invalid record method source rejected");}catch(const abc::Error& e){check(out.str().empty()&&!e.russian.empty(),"Static record method error before output");}
 }
 abc::ExecutionOptions limited;limited.call_limit=8;error([&]{run("type R=record procedure Again;begin Self.Again;end;end;begin var r:R;r.Again;end.",limited);},"E_LIMIT");
 auto p=abc::compile("type I=interface procedure F;end;R=record(I)public procedure F;begin end;end;begin var i:I:=new R;i.F;end.");
 auto bad=p;for(auto& routine:bad.routines)if(routine.owner!=abc::Type::invalid)routine.parameters[0].by_reference=false;error([&]{abc::verify(bad);},"E_BYTECODE");
 bad=p;for(auto& type:bad.types)if(type.kind==abc::CompoundKind::record)type.native_record=abc::NativeRecord::ordinal_range;error([&]{abc::verify(bad);},"E_BYTECODE");
}
void retained_arrays(){
 const auto fixtures=std::filesystem::path(abc::from_utf8(__FILE__)).parent_path()/"fixtures";std::array<abc::Program,4> programs;
 for(int owner=0;owner<2;++owner)for(int kind=0;kind<2;++kind){std::ifstream source(fixtures/("record-list-alias-"+std::to_string(owner)+"-"+std::to_string(kind)+".pas"));check(bool(source),"Closed retained array fixture exists");std::ostringstream text;text<<source.rdbuf();programs[owner*2+kind]=abc::compile(text.str());}
 std::ifstream data(fixtures/"record-list-alias-reference.tsv");check(bool(data),"Independent retained array corpus exists");std::string row;int rows=0;
 while(std::getline(data,row)){if(!row.empty()&&row.back()=='\r')row.pop_back();if(row.empty()||row.front()=='#')continue;const auto f=split(row);if(f.size()!=8){check(false,"Malformed retained array row");continue;}
  std::istringstream in(f[2]+" "+f[3]+" "+f[4]+" "+f[5]);std::ostringstream out;std::string code="ok";try{abc::execute(programs.at(std::stoi(f[0])*2+std::stoi(f[1])),in,out);}catch(const abc::Error& e){code=e.code;check(!e.russian.empty()&&*e.what(),"Bilingual retained array error");}
  check(code==f[7]&&out.str()==decode(f[6]),row+" actual "+code+" "+out.str());++rows;
 }check(rows==1560,"All independent retained array outcomes checked");
}
void bound_methods(){
 for(const auto source:{
  "uses Collections;type R=record n:integer;end;begin var data:=new Collections.DynArray<R>(1);data[0].n:=5;end.",
  "uses Collections;type R=record n:integer;end;procedure Change(var value:R);begin value.n:=7;end;begin var data:=new Collections.DynArray<R>(1);Change(data[0]);end.",
  "uses Collections;type R=record n:integer;end;begin var data:=new Collections.AssocArray<integer,R>;data[1].n:=9;end.",
  "uses Collections;type R=record n:integer;end;begin var data:=new Collections.LinkedList<R>;var item:R;data.AddLast(item);data.First.Value.n:=11;end."})
  error([&]{abc::compile(source);},"E_TYPE");
 for(const auto source:{
  "type R=record procedure Reset;begin Self:=new R;end;end;begin Write('bad');end.",
  "type R=record x:integer;constructor Create(value:integer);begin Self:=default(R);x:=value;end;end;begin Write('bad');end.",
  "type R=record x:integer;property Value:integer read x write begin Self:=new R;end;end;begin Write('bad');end.",
  "type R=record function ToString:string;override;begin Self:=new R;Result:='';end;end;begin Write('bad');end."}){
  std::istringstream in;std::ostringstream out;
  error([&]{abc::execute(abc::compile(source),in,out);},"E_TYPE");
  check(out.str().empty(),"Record Self assignment must fail before execution");
 }
 for(const auto source:{
  "type R=record function F(value:integer):integer:=value;end;begin var item:R;var wrong:string->integer:=item.F;end.",
  "type R=record procedure F(var value:integer);begin Inc(value);end;end;begin var item:R;var wrong:integer->():=item.F;end.",
  "type R=record function F(params values:array of integer):integer:=values.Length;end;begin var item:R;var wrong:integer->integer:=item.F;end."})
  error([&]{abc::compile(source);},"E_TYPE");
 auto p=abc::compile("type R=record n:integer;function F(value:integer):integer;begin n+=value;Result:=n;end;end;begin var item:R;var method:integer->integer:=item.F;Writeln(method(1));end.");
 bool found=false;
 for(auto& instruction:p.code)if(instruction.op==abc::Op::require_method_target){
  found=true;instruction.operand=1;break;
 }
 check(found,"Bound record method keeps a verified value receiver");
 error([&]{abc::verify(p);},"E_BYTECODE");
 const auto looping=abc::compile("type R=record function F(value:integer):integer;begin while True do begin end;end;end;begin var item:R;var method:integer->integer:=item.F;Writeln(Arr(1).Select(method).First);end.");
 abc::ExecutionOptions options;options.instruction_limit=2000;std::istringstream in;std::ostringstream out;
 error([&]{abc::execute(looping,in,out,options);},"E_LIMIT");
 std::size_t polls=0;options.instruction_limit=1000000;options.cancelled=[&]{return ++polls>2;};
 error([&]{abc::execute(looping,in,out,options);},"E_CANCELLED");
}
}
namespace {
void bound_identity(){
 const auto source="uses System.Collections.Generic;type C=class public function F:integer:=1;end;begin var owner:=new C;var a:()->integer:=owner.F;var b:()->integer:=owner.F;var eq:=EqualityComparer&<()->integer>.Default;Writeln(eq.Equals(a,b),'|',a(),'|',b());end.";
 auto program=abc::compile(source);
 std::size_t helpers=0;bool changed=false;
 for(auto& routine:program.routines)if(routine.name.starts_with("$bound_method_") && ++helpers==2){
  for(std::size_t n=0;n<routine.code.size();++n)if(routine.code[n].op==abc::Op::call_user){
   const auto index=program.constants.size();program.constants.push_back(std::int32_t{1});
   const auto location=routine.code[n].location;
   routine.code.insert(routine.code.begin()+n+1,{{abc::Op::push,abc::Type::integer,index,location},{abc::Op::add,abc::Type::integer,0,location}});
   changed=true;break;
  }
 }
 check(changed,"A saved method thunk was modified for structural identity validation");
 abc::verify(program);std::istringstream in;std::ostringstream out;abc::execute(program,in,out);
 check(out.str()=="False|1|2\n","A changed thunk body must not share the original method identity");
 abc::ExecutionOptions options;options.instruction_limit=2000;
 check(run("uses System.Collections.Generic;type C=class public function F:integer;begin while True do begin end;end;end;begin var owner:=new C;var a:()->integer:=owner.F;var b:()->integer:=owner.F;var eq:=EqualityComparer&<()->integer>.Default;Writeln(eq.Equals(a,b),'|',eq.GetHashCode(a)=eq.GetHashCode(b));end.",options)=="True|True\n","Bound method equality and hashing must not invoke the method");
 for(const auto& shape:std::array<std::pair<const char*,const char*>,4>{{{"GetType","()->System.Type"},{"GetHashCode","()->integer"},{"ToString","()->string"},{"Equals","Object->boolean"}}}){
  auto intrinsic=abc::compile("uses System.Collections.Generic;type Fn="+std::string(shape.second)+";C=class end;begin var owner:Object:=new C;var a:Fn:=owner."+shape.first+";var b:Fn:=owner."+shape.first+";Writeln(EqualityComparer&<Fn>.Default.Equals(a,b));end.");
  std::size_t count=0;bool modified=false;
  for(auto& routine:intrinsic.routines)if(routine.name.starts_with("$stdlib.bound_") && ++count==2){
   for(std::size_t n=0;n<routine.code.size();++n)if(routine.code[n].op==abc::Op::store){
    const auto store=routine.code[n];auto load=store;load.op=abc::Op::load;
    routine.code.insert(routine.code.begin()+n,{store,load});modified=true;break;
   }
  }
  check(modified,"An intrinsic method thunk was modified");abc::verify(intrinsic);
  std::istringstream input;std::ostringstream output;abc::execute(intrinsic,input,output);
  check(output.str()=="False\n","Modified intrinsic thunk bodies must retain separate identities");
 }
 for(const auto& shape:std::array<std::pair<const char*,const char*>,2>{{{"ToString","()->string"},{"Push","integer->()"}}}){
  auto native=abc::compile("uses System.Collections.Generic,Collections;type Fn="+std::string(shape.second)+";begin var owner:=new Collections.Stack<integer>;var a:Fn:=owner."+shape.first+";var b:Fn:=owner."+shape.first+";Writeln(EqualityComparer&<Fn>.Default.Equals(a,b));end.");
  std::size_t count=0;bool modified=false;
  for(auto& routine:native.routines)if(routine.name.starts_with("$native_bound_method_") && ++count==2){
   if(routine.result==abc::Type::unit){
    const auto slot=routine.captures[0];const auto type=native.locals[slot].type;const auto location=routine.code.back().location;
    routine.code.insert(routine.code.end()-1,{{abc::Op::load,type,slot,location},{abc::Op::endpoint_call,type,static_cast<std::size_t>(abc::EndpointMethod::is_empty),location},{abc::Op::drop,abc::Type::boolean,0,location}});modified=true;
   }else for(std::size_t n=0;n<routine.code.size();++n)if(routine.code[n].op==abc::Op::store){
    const auto store=routine.code[n];auto load=store;load.op=abc::Op::load;
    routine.code.insert(routine.code.begin()+n,{store,load});modified=true;break;
   }
  }
  check(modified,"A native collection method thunk was modified");abc::verify(native);
  std::istringstream input;std::ostringstream output;abc::execute(native,input,output);
  check(output.str()=="False\n","Modified collection thunk bodies must retain separate identities");
 }
}
}
int main(){try{reference();semantics();retained_arrays();bound_methods();bound_identity();}catch(const std::exception& e){check(false,e.what());}std::cout<<checks<<" record method checks, "<<failures<<" failures\n";return failures?1:0;}
