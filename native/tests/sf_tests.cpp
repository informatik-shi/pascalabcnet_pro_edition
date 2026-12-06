#include "abc/core.hpp"
#include "../src/grouping.hpp"
#include "../src/ml_labels.hpp"
#include "../src/runtime_values.hpp"
#include "../src/composite_format.hpp"
#include "../src/number_format.hpp"
#include "../src/matrix_spectral.hpp"
#include <bit>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <source_location>
#include <limits>
namespace {
int failures=0;
void check(bool value,const char* message){if(!value){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view code={},std::source_location location=std::source_location::current()){
    try{action();std::cerr<<"Missing diagnostic "<<code<<" at test line "<<location.line()<<'\n';check(false,"Expected an SF diagnostic");}
    catch(const abc::Error& failure){
        const bool valid=(code.empty() || failure.code==code) && !failure.russian.empty();
        if(!valid)std::cerr<<"Actual diagnostic at test line "<<location.line()<<": "<<failure.code<<" "<<failure.what()<<'\n';
        check(valid,"Wrong or untranslated SF diagnostic");
    }
}
std::string run(std::string_view source,std::string_view input={}){
    auto program=abc::compile(source);std::istringstream in{std::string(input)};std::ostringstream out;
    abc::execute(program,in,out);return out.str();
}
}
int main(){
    {
        std::ifstream input(std::filesystem::path(abc::from_utf8(__FILE__)).parent_path()/"reference"/"vector-general-format-invariant-reference.out");check(bool(input),"Original Framework Vector format corpus must be present");
        std::string row;std::size_t count=0,mismatches=0;
        while(std::getline(input,row)){
            if(row.ends_with('\r'))row.pop_back();const auto first=row.find('|'),second=row.find('|',first+1);
            check(first!=row.npos && second!=row.npos,"Malformed original Vector format row");if(second==row.npos)continue;
            const auto bits=static_cast<std::uint64_t>(std::stoull(row.substr(0,first),nullptr,16));const auto specifier=abc::from_utf8("G"+row.substr(first+1,second-first-1));
            const auto actual=abc::to_utf8(abc::format_vector_number(std::bit_cast<double>(bits),specifier,abc::NumberFormatSettings{},{}));
            if(actual!=row.substr(second+1)){if(mismatches++<8)std::cerr<<"Vector format corpus row "<<count+1<<": "<<row<<" actual="<<actual<<'\n';}++count;
        }
        check(count==2048,"Original Framework Vector format corpus must retain all 2048 independent rows");check(mismatches==0,"Vector G formats must match the independent Framework bit corpus");
    }
    for(const auto source:{
        "begin var v:SF.int;end.","begin Writeln(RI);end.",
        "uses SF;begin RI('prompt');end.","uses SF;begin RlnI(1);end.",
        "uses SF;begin Writeln(SF.bool(1));end.","uses SF;begin SF.int();end.",
        "uses SF;begin var f:SF.FunR:=SF.RI;end.",
        "uses SF;begin var f:integer->integer:=SF.RI;end.",
        "uses SF;begin var v:SF.Unknown;end.",
        "uses SF;begin var SF:=1;Writeln(SF.RI);end."})error([&]{abc::compile(source);});
    check(run("uses SF;type int=real;function RI:integer:=77;begin var n:int:=1.5;var exact:SF.int:=2;Writeln(n,'|',RI,'|',exact);end.")=="1.5|77|2\n","Imported SF names must allow user shadowing");
    check(run("uses SF;type FunI=real;begin var x:FunI:=2.5;var f:SF.FunI:=SF.RI;Writeln(x,'|',f());end.","9")=="2.5|9\n","Qualified SF aliases must bypass a local type alias");
    for(const auto name:{"RI","RI64","RBI","RR"}){
        error([&]{run("uses SF;begin Writeln("+std::string(name)+");end.","invalid");});
    }
    try{run("uses SF;begin\nvar f:SF.FunI:=SF.RI;\nWriteln(f());end.","bad");check(false,"Expected saved SF reader failure");}
    catch(const abc::Error& failure){check(failure.location.line==3 && !failure.russian.empty(),"Saved SF readers must report their external call site");}
    for(const auto prefix:{"RI","RR","RC","RS","RlnI","RlnR","RlnC","RlnS"})for(int count=2;count<=4;++count){
        const auto name=std::string(prefix)+std::to_string(count);
        error([&]{abc::compile("uses SF;begin SF."+name+"('prompt');end.");},"E_TYPE");
        error([&]{abc::compile("uses SF;begin var f:SF.FunI:=SF."+name+";end.");},"E_TYPE");
    }
    for(const auto name:{"RAI","RAR"}){
        error([&]{abc::compile("uses SF;begin SF."+std::string(name)+"();end.");},"E_TYPE");
        error([&]{abc::compile("uses SF;begin var f:real->array of integer:=SF."+std::string(name)+";end.");},"E_TYPE");
        error([&]{run("uses SF;begin SF."+std::string(name)+"(-1);end.");},"E_RANGE");
    }
    error([&]{abc::compile("uses SF;function RAI(n:integer):string:='local';begin Writeln(RAI(2));end.");},"E_UNSUPPORTED");
    try{run("uses SF;type F=()->(integer,integer);begin\nvar f:F:=SF.RI2;\nWriteln(f());end.","1 invalid");check(false,"Expected saved tuple input failure");}
    catch(const abc::Error& failure){check(failure.location.line==3 && !failure.russian.empty(),"Saved tuple reader must report its external call site");}
    for(bool cancel:{false,true}){
        const auto program=abc::compile("uses SF;begin Writeln(SF.RAI(3));end.");
        abc::ExecutionOptions options;options.instruction_limit=cancel ? 10000 : 1;options.cancelled=[cancel]{return cancel;};
        std::istringstream input("1 2 3");std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},cancel ? "E_CANCELLED" : "E_LIMIT");
    }
    {
        const auto program=abc::compile("uses SF;begin Writeln(SF.RAI(100));end.");
        abc::ExecutionOptions options;options.allocation_limit=10;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(input.tellg()==0,"Allocation failure must precede input consumption");
    }
    for(const auto source:{
        "begin var v:=12;Writeln(v.D(3));end.",
        "uses SF;begin Writeln(SF.D(12,3));end.","uses SF;begin Writeln(D(12,3));end.",
        "uses SF;begin var v:shortint:=12;Writeln(v.D(3));end.",
        "uses SF;begin var v:=12;var f:integer->boolean:=v.D;end.",
        "uses SF;begin var v:=12;Writeln(v.ND);end.",
        "uses SF;begin ReMin(1,2);end.",
        "uses SF;begin var n:shortint:=1;ReMax(n,2);end.",
        "uses SF;begin var f:(integer,integer)->integer:=SF.ReMin;end."})error([&]{abc::compile(source);});
    for(const auto name:{"D","ND"}){
        error([&]{run("uses SF;begin var n:integer:=-MaxInt-1;Writeln(n."+std::string(name)+"(-1));end.");},"E_OVERFLOW");
        error([&]{run("uses SF;begin var n:=12;Writeln(n."+std::string(name)+"(0));end.");},"E_DIV_ZERO");
    }
    {
        auto program=abc::compile("uses SF;begin var n:=3;ReMin(n,2);end.");bool changed=false;
        for(auto& instruction:program.code)if(instruction.op==abc::Op::ref_local){instruction.type=abc::Type::real;changed=true;break;}
        check(changed,"Missing SF var reference");error([&]{abc::verify(program);},"E_BYTECODE");
    }
    for(const auto name:{"ToI","ToR","ToW","ToIs","ToRs","Len"}){
        error([&]{abc::compile("begin var s:='12';Writeln(s."+std::string(name)+");end.");});
        error([&]{abc::compile("uses SF;begin var s:='12';Writeln(s."+std::string(name)+"(1));end.");},"E_TYPE");
        error([&]{run("uses SF;begin var s:string:=nil;Writeln(s."+std::string(name)+");end.");},std::string_view(name)=="ToR" ? "E_ARGUMENT" : "E_NIL");
    }
    for(const auto source:{
        "uses SF;begin Writeln(SF.ToI('12'));end.","uses SF;begin Writeln(ToI('12'));end.",
        "uses SF;begin var s:='12';var f:()->integer:=s.ToI;end.",
        "uses SF;begin var a:array[1..3] of integer;Writeln(a.Len);end.",
        "uses SF;begin var a:=new integer[2,3];Writeln(a.Len);end.",
        "uses SF;begin var a:array of ^integer;Writeln(a.Len);end."})error([&]{abc::compile(source);});
    error([&]{run("uses SF;begin var a:array of integer;Writeln(a.Len);end.");},"E_NIL");
    for(const auto name:{"ToI","ToR","ToIs","ToRs"})
        error([&]{run("uses SF;begin var s:='bad';Writeln(s."+std::string(name)+");end.");},"E_FORMAT");
    for(const auto source:{
        "uses SF;begin var a:array of integer;Writeln(a.ToS);end.",
        "uses SF;begin var a:array of integer;Writeln(a.ToS(','));end.",
        "uses SF;begin var a:array of integer;Writeln(a.JtS);end.",
        "uses SF;begin var a:array of integer;Writeln(a.Str);end.",
        "uses SF;begin var a:array of string;Writeln(a.Concat);end.",
        "uses SF;begin var a:string:=nil;Writeln(a.ToS);end.",
        "uses SF;begin var a:Object;Writeln(a.ToS);end."})error([&]{run(source);},"E_NIL");
    for(const auto source:{
        "uses SF;begin Writeln(SF.ToS(42));end.",
        "uses SF;begin var a:=Arr(1,2);Writeln(a.JtS(1));end.",
        "uses SF;begin var a:=Arr(1,2);Writeln(a.Str(','));end.",
        "uses SF;begin var a:=Arr(1,2);Writeln(a.Concat);end.",
        "uses SF;begin var a:=42;var f:()->string:=a.ToS;end."})error([&]{abc::compile(source);});
    check(run("uses SF;begin var a:=Arr(1,2);Writeln(a.JtS(nil));end.")=="12\n","Nil join delimiter must be empty");
    {
        const auto program=abc::compile("uses SF;begin Writeln(Range(1,1000).JtS);end.");
        abc::ExecutionOptions options;options.instruction_limit=40;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"Join failure must precede output");
    }
    {
        const auto program=abc::compile("uses SF;type C=class public function ToString:string;override;begin while True do begin end;end;end;begin var value:=new C;Writeln(value.ToS);end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"ToS callback limits must precede output");
    }
    for(const auto name:{"ToA","ToL","ToHS","ToSS","Dst"}){
        error([&]{run("uses SF;begin var values:array of integer;var result:=values."+std::string(name)+";end.");},"E_ARGUMENT");
        error([&]{abc::compile("uses SF;begin var values:=Arr(1,2);var result:=values."+std::string(name)+"(nil);end.");},"E_TYPE");
        error([&]{abc::compile("uses SF;begin var values:array of ^integer;var result:=values."+std::string(name)+";end.");},"E_TYPE");
    }
    {
        const auto program=abc::compile("uses SF;begin var result:=Range(1,1000).ToA;end.");
        abc::ExecutionOptions options;options.instruction_limit=40;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");
    }
    for(const auto type:{"integer","real"}){
        error([&]{run("uses SF;begin var values:array of "+std::string(type)+";var result:=values.Av;end.");},"E_ARGUMENT");
        error([&]{run("uses SF;begin var values:=new "+std::string(type)+"[0];var result:=values.Av;end.");},"E_EMPTY");
    }
    for(const auto source:{
        "uses SF;begin var values:=Arr(int64(1),int64(2));Writeln(values.Av);end.",
        "uses SF;begin var values:=Arr(single(1),single(2));Writeln(values.Av);end.",
        "uses SF;begin var values:=Arr(1,2);Writeln(values.Av(1));end."})error([&]{abc::compile(source);},"E_TYPE");
    {
        const auto program=abc::compile("uses SF;begin Writeln(Range(1,1000).Av);end.");
        abc::ExecutionOptions options;options.instruction_limit=40;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"Average limit must precede output");
    }
    error([&]{run("uses SF;begin var values:array of integer;var result:=values.Cnt;end.");},"E_ARGUMENT");
    for(const auto source:{
        "uses SF;begin var values:=Arr(1,2);Writeln(values.Cnt(1,2));end.",
        "uses SF;begin var values:=Arr(1,2);Writeln(values.Cnt(x->x));end."})error([&]{abc::compile(source);},"E_TYPE");
    for(const auto source:{
        "uses SF;begin var values:array[1..3] of integer;Writeln(values.H);end.",
        "uses SF;begin var values:array[1..3] of integer;Writeln(values.Eq(Arr(0,0,0)));end.",
        "uses SF;begin var values:array[1..3] of integer;Writeln(Arr(0,0,0).Eq(values));end.",
        "uses SF;begin var values:=Arr(1,2);Writeln(values.H(1));end.",
        "uses SF;begin var values:=Arr(1,2);Writeln(values.Eq(Arr(1.0,2.0)));end."})error([&]{abc::compile(source);},"E_TYPE");
    {
        const auto program=abc::compile("uses SF;type C=class public function Equals(other:Object):boolean;override;begin while True do begin end;end;end;begin var first:=new C;var second:=new C;Writeln(Arr(first).Eq(Arr(second)));end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"Eq callback limits must precede output");
    }
    for(const auto name:{"IMin","IMax","IndexMin","IndexMax"}){
        error([&]{run("uses SF;begin var values:array of integer;Writeln(values."+std::string(name)+");end.");},"E_NIL");
        error([&]{run("uses SF;begin var values:=new integer[0];Writeln(values."+std::string(name)+");end.");},"E_ARGUMENT");
    }
    for(const auto name:{"IndexMin","IndexMax"})for(int index:{-1,2})
        error([&]{run("begin var values:=Arr(1,2);Writeln(values."+std::string(name)+"("+std::to_string(index)+"));end.");},"E_RANGE");
    for(const auto source:{
        "uses SF;begin var values:=Arr(1,2);Writeln(values.IMin(1));end.",
        "uses SF;begin var values:=new Object[2];Writeln(values.IMax);end.",
        "uses SF;type E=(First,Second);begin var values:=Arr(E.First,E.Second);Writeln(values.IMin);end.",
        "uses SF;begin var values:=Arr(Rec(1,2),Rec(2,3));Writeln(values.IMax);end."})error([&]{abc::compile(source);},"E_TYPE");
    {
        const auto program=abc::compile("uses SF,System;type C=class(IComparable<C>) public function CompareTo(other:C):integer;begin while True do begin end;end;end;begin var first:=new C;var second:=new C;Writeln(Arr(first,second).IMin);end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"Index comparison callback limits must precede output");
    }
    error([&]{run("uses SF,System;type C=class(IComparable<C>) public function CompareTo(other:C):integer:=0;end;begin var values:=new C[2];values[0]:=new C;Writeln(values.IMin);end.");},"E_NIL");
    try{run("uses SF;begin\nvar values:=Arr(1);var first:=values.IMin;\nvalues:=new integer[0];Writeln(values.IMin);end.");check(false,"Expected reused extrema helper failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==3 && !failure.russian.empty(),"Cached extrema helpers must retain the current external source location");}
    for(const auto name:{"IndexMin","IndexMax","LastIndexMin","LastIndexMax"}){
        for(const auto container:{"array of integer","List<integer>"})
            error([&]{run("begin var values:"+std::string(container)+";Writeln(values."+name+");end.");},"E_NIL");
        for(const auto factory:{"new integer[0]","new List<integer>"})
            error([&]{run("begin var values:="+std::string(factory)+";Writeln(values."+name+"(-1));end.");},"E_ARGUMENT");
        for(const auto factory:{"Arr(1,2)","new List<integer>(Arr(1,2))"})for(int index:{-1,2})
            error([&]{run("begin var values:="+std::string(factory)+";Writeln(values."+name+"("+std::to_string(index)+"));end.");},"E_RANGE");
        for(const auto factory:{"Arr(1,2)","new List<integer>(Arr(1,2))"})
            error([&]{abc::compile("begin var values:="+std::string(factory)+";Writeln(values."+name+"(0,1));end.");},"E_TYPE");
    }
    for(const auto name:{"IndexMin","IndexMax"})for(const auto factory:{"words","new List<string>(words)"})
        error([&]{run("uses SF;begin var words:=new string[2];words[0]:='a';words[1]:=nil;var values:="+std::string(factory)+";Writeln(values."+name+");end.");},"E_NIL");
    for(const auto name:{"LastIndexMin","LastIndexMax"})for(const auto factory:{"words","new List<string>(words)"})
        error([&]{run("uses SF;begin var words:=new string[2];words[1]:='a';words[0]:=nil;var values:="+std::string(factory)+";Writeln(values."+name+");end.");},"E_NIL");
    for(const auto name:{"IMin","IMax"})
        error([&]{run("uses SF;begin var words:=new string[2];words[0]:='a';words[1]:=nil;Writeln(words."+std::string(name)+");end.");},"E_NIL");
    for(const auto name:{"IndexMin","IndexMax","LastIndexMin","LastIndexMax"})
        error([&]{abc::compile("begin var values:=new List<Object>;Writeln(values."+std::string(name)+");end.");},"E_TYPE");
    {
        const auto program=abc::compile("uses System;type C=class(IComparable<C>) public function CompareTo(other:C):integer;begin while True do begin end;end;end;begin var values:=new List<C>;values.Add(new C);values.Add(new C);Writeln(values.LastIndexMin);end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"List comparison callback limits must precede output");
    }
    for(const auto factory:{"Arr(1,2)","new integer[0]"}){
        error([&]{run("uses SF;begin var values:="+std::string(factory)+";var p:integer->boolean;Writeln(values.Cnt(p));end.");},"E_ARGUMENT");
        error([&]{run("uses SF;begin var values:="+std::string(factory)+";Writeln(values.Cnt(nil));end.");},"E_ARGUMENT");
    }
    for(const auto name:{"Cnt","CountOf"})
        error([&]{run("uses SF;begin var values:array of integer;Writeln(values."+std::string(name)+"(2));end.");},"E_NIL");
    error([&]{run("uses SF;begin var values:array of integer;Writeln(values.Cnt(x->True));end.");},"E_ARGUMENT");
    {
        const auto program=abc::compile("uses SF;function Source:array of integer;begin Writeln('source');Result:=nil;end;function Predicate:integer->boolean;begin Writeln('predicate');Result:=nil;end;begin Writeln(Source.Cnt(Predicate));end.");
        std::istringstream input;std::ostringstream output;
        try{abc::execute(program,input,output);check(false,"Expected nil Cnt source");}
        catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && std::string(failure.what()).find("source")!=std::string::npos && !failure.russian.empty(),"Cnt must validate source before predicate after both expressions");}
        check(output.str()=="source\npredicate\n","Cnt must evaluate both argument expressions once before validation");
    }
    {
        const auto program=abc::compile("uses SF;type C=class public function Equals(other:Object):boolean;override;begin while True do begin end;end;end;begin var a:=new C;var b:=new C;Writeln(Arr(a).Cnt(b));end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"Count value Equals callbacks must retain resource limits");
    }
    {
        const auto program=abc::compile("uses SF;begin Writeln(Range(1,1000).Cnt(x->True));end.");
        abc::ExecutionOptions options;options.instruction_limit=40;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"Count predicate limits must precede output");
    }
    for(const auto name:{"Sel","Wh","SelM"}){
        const auto output=std::string_view(name)=="Wh" ? "boolean" : std::string_view(name)=="SelM" ? "sequence of integer" : "integer";
        for(const auto factory:{"Arr(1,2)","new integer[0]"})
            error([&]{run("uses SF;begin var values:="+std::string(factory)+";var f:integer->"+output+";var result:=values."+name+"(f);end.");},"E_ARGUMENT");
        error([&]{abc::compile("uses SF;begin var values:=Arr(1,2);var result:=values."+std::string(name)+"(nil);end.");},"E_TYPE");
        error([&]{abc::compile("uses SF;begin var values:=Arr(1,2);var result:=values."+std::string(name)+";end.");},"E_TYPE");
    }
    for(const auto source:{
        "uses SF;begin var result:=Arr(1,2).Wh(x->x);end.",
        "uses SF;begin var result:=Arr(1,2).SelM((x,i)->Arr(x,i));end.",
        "uses SF;begin var result:=Arr(1,2).SelM(x->x);end.",
        "uses SF;begin var result:=Arr(1,2).Sel((x,i,j)->x);end."})error([&]{abc::compile(source);},"E_TYPE");
    {
        const auto program=abc::compile("uses SF;function Source:array of integer;begin Writeln('source');Result:=nil;end;function Selector:integer->integer;begin Writeln('selector');Result:=nil;end;begin var result:=Source.Sel(Selector);end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");
        check(output.str()=="source\nselector\n","Projection expressions must both run once before validation");
    }
    check(run("uses SF;begin var f:integer->sequence of integer:=x->nil;var result:=Arr(1,2).SelM(f);Writeln('created');end.")=="created\n","Nil inner SelectMany sequence must fail only during enumeration");
    error([&]{run("uses SF;begin var f:integer->sequence of integer:=x->nil;var result:=Arr(1,2).SelM(f);Writeln(result.JtS);end.");},"E_NIL");
    {
        const auto program=abc::compile("uses SF;function MapValue(x:integer):integer;begin while True do begin end;end;begin var result:=Arr(1).Sel(MapValue);Writeln(result.JtS);end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"Projection callback resource failure must precede output");
    }
    for(const auto name:{"Tr","Filt"}){
        const auto output=std::string_view(name)=="Tr" ? "integer" : "boolean";
        for(const auto factory:{"Arr(1,2)","new integer[0]"})
            error([&]{run("uses SF;begin var values:="+std::string(factory)+";var f:integer->"+output+";var result:=values."+name+"(f);end.");},"E_ARGUMENT");
        error([&]{run("uses SF;begin var values:array of integer;var result:=values."+std::string(name)+"(x->"+(std::string_view(name)=="Tr" ? "x" : "True")+");end.");},"E_ARGUMENT");
        const auto program=abc::compile("uses SF;begin var values:array of integer;var f:integer->"+std::string(output)+";var result:=values."+name+"(f);end.");
        std::istringstream input;std::ostringstream stream;
        try{abc::execute(program,input,stream);check(false,"Expected nil SF array callback");}
        catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && std::string(failure.what()).find("function")!=std::string::npos && !failure.russian.empty(),"Array wrappers must validate the callback before the nil array");}
    }
    error([&]{run("uses SF;begin var values:array of integer;Tr(values,x->x);end.");},"E_NIL");
    error([&]{run("uses SF;begin var values:array of integer;var f:integer->integer;Tr(values,f);end.");},"E_ARGUMENT");
    error([&]{run("uses SF;begin var values:=new integer[0];Tr(values,nil);end.");},"E_ARGUMENT");
    error([&]{run("uses SF;begin var values:array of integer;Rev(values);end.");},"E_ARGUMENT");
    error([&]{run("uses SF;begin var values:array of integer;var result:=values.Rev;end.");},"E_ARGUMENT");
    for(const auto source:{
        "uses SF;begin var values:=Arr(1,2);var result:=values.Filt((x,i)->True);end.",
        "uses SF;begin var values:=Arr(1,2);var result:=values.Tr(x->1.5);end.",
        "uses SF;begin var values:=Arr(1,2);Tr(values,(x,i)->x);end.",
        "uses SF;begin var values:array[2..4] of integer;var result:=values.Filt(x->True);end.",
        "uses SF;type Integers=array of integer;ReverseAction=procedure(a:Integers);begin var f:ReverseAction:=SF.Rev;end."})error([&]{abc::compile(source);},"E_TYPE");
    check(run("uses SF;begin var values:=Arr(1,2);SF.Rev&<integer>(values);SF.Tr&<integer>(values,x->x+1);Writeln(values.JtS(','));end.")=="3,2\n","Explicit SF procedure invocations must use the declared element type");
    {
        const auto program=abc::compile("uses SF;function MapValue(x:integer):integer;begin while True do begin end;end;begin var values:=Arr(1,2);Tr(values,MapValue);Writeln('done');end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"Mutating SF callback limits must precede final output");
    }
    error([&]{run("uses SF;begin var values:array of integer;var d:=values.ToD(x->x);end.");},"E_ARGUMENT");
    for(const auto factory:{"Arr(1,2)","new integer[0]"}){
        error([&]{run("uses SF;begin var values:="+std::string(factory)+";var key:integer->integer;var d:=values.ToD(key);end.");},"E_ARGUMENT");
        error([&]{run("uses SF;begin var values:="+std::string(factory)+";var value:integer->integer;var d:=values.ToD(x->x,value);end.");},"E_ARGUMENT");
    }
    for(const auto source:{
        "uses SF;begin var d:=Arr(1,2).ToD(nil);end.",
        "uses SF;begin var d:=Arr(1,2).ToD((x,i)->x);end.",
        "uses SF;begin var d:=Arr(1,2).ToD(x->x,x->x,x->x);end.",
        "uses SF;begin var d:=Arr(1,2).ToD;end."})error([&]{abc::compile(source);},"E_TYPE");
    {
        const auto program=abc::compile("uses SF;function Source:array of integer;begin Writeln('source');Result:=nil;end;function KeySelector:integer->integer;begin Writeln('key');Result:=nil;end;function ValueSelector:integer->integer;begin Writeln('value');Result:=nil;end;begin var d:=Source.ToD(KeySelector,ValueSelector);end.");
        std::istringstream input;std::ostringstream output;
        try{abc::execute(program,input,output);check(false,"Expected nil ToD source");}
        catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && std::string(failure.what()).find("source")!=std::string::npos && !failure.russian.empty(),"ToD source validation must precede selector validation");}
        check(output.str()=="source\nkey\nvalue\n","ToD must evaluate source and both selectors once before validation");
    }
    {
        const auto program=abc::compile("uses SF;function Key(x:integer):string:=nil;function Value(x:integer):integer;begin Write('V');Result:=x;end;begin var d:=Arr(1,2).ToD(Key,Value);end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");
        check(output.str()=="V","ToD must invoke the value selector before rejecting a nil key");
    }
    {
        const auto program=abc::compile("uses SF;function Key(x:integer):integer;begin Write('K');Result:=1;end;function Value(x:integer):integer;begin Write('V');Result:=x;end;begin var d:=Arr(1,2).ToD(Key,Value);end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_KEY_DUPLICATE");
        check(output.str()=="KVKV","ToD must invoke both selectors before rejecting the duplicate key");
    }
    {
        const auto program=abc::compile("uses SF;function Key(x:integer):integer;begin while True do begin end;end;begin var d:=Arr(1).ToD(Key);Writeln('done');end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"ToD selector limits must precede final output");
    }
    for(const auto name:{"Agr","Aggregate"}){
        error([&]{run("uses SF;begin var values:array of integer;var result:=values."+std::string(name)+"(7,(acc,x)->acc+x);end.");},"E_ARGUMENT");
        for(const auto factory:{"Arr(1,2)","new integer[0]"}){
            error([&]{run("uses SF;begin var values:="+std::string(factory)+";var f:(integer,integer)->integer;var result:=values."+name+"(7,f);end.");},"E_ARGUMENT");
            error([&]{run("uses SF;begin var values:="+std::string(factory)+";var result:=values."+name+"(7,nil);end.");},"E_ARGUMENT");
        }
    }
    check(run("uses SF;begin var empty:=new integer[0];var f:(string,integer)->string:=(acc,x)->acc+x;Writeln(empty.Agr(nil,f)=nil);end.")=="True\n","Empty Aggregate must return the typed nil seed");
    for(const auto source:{
        "uses SF;begin var result:=Arr(1,2).Agr(0,x->x);end.",
        "uses SF;begin var result:=Arr(1,2).Agr(0,(acc,x)->1.5);end.",
        "uses SF;begin var result:=Arr(1,2).Agr(nil,nil);end."})error([&]{abc::compile(source);},"E_TYPE");
    check(run("begin Writeln(Arr(1,2).Aggregate((acc,x)->acc+x));end.")=="3\n","Unseeded Aggregate must start with the first element");
    error([&]{abc::compile("uses SF;function Wide(acc:int64;x:integer):int64:=acc+x;begin var result:=Arr(1,2).Agr(0,Wide);end.");},"E_TYPE");
    {
        const auto program=abc::compile("uses SF;function Source:array of integer;begin Write('S');Result:=nil;end;function Seed:integer;begin Write('I');Result:=7;end;function FunctionValue:(integer,integer)->integer;begin Write('F');Result:=nil;end;begin var result:=Source.Agr(Seed,FunctionValue);end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");
        check(output.str()=="SIF","Aggregate must evaluate source, seed and function once before validation");
    }
    {
        const auto program=abc::compile("uses SF;function Combine(acc,x:integer):integer;begin while True do begin end;end;begin Writeln(Arr(1).Agr(0,Combine));end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"Aggregate callback limits must precede final output");
    }
    {
        const auto program=abc::compile("uses SF;var values:=new List<integer>(Arr(1,2));function Combine(acc,x:integer):integer;begin Write('C');values.Add(9);Result:=acc+x;end;begin Writeln(values.Agr(0,Combine));end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_MODIFIED");
        check(output.str()=="C","Aggregate must retain List iterator version checks");
    }
    try{run("uses SF;begin\nvar f:(integer,integer)->integer:=(acc,x)->acc+x;var values:=Arr(1);var first:=values.Agr(0,f);\nvalues:=nil;Writeln(values.Agr(0,f));end.");check(false,"Expected reused Aggregate failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==3 && !failure.russian.empty(),"Cached Aggregate helpers must retain the current external source location");}
    error([&]{run("begin var empty:=new integer[0];Writeln(empty.Aggregate((acc,x)->acc+x));end.");},"E_EMPTY");
    for(const auto factory:{"Arr(1)","new integer[0]"})
        error([&]{run("begin var values:="+std::string(factory)+";Writeln(values.Aggregate(nil));end.");},"E_ARGUMENT");
    error([&]{run("begin var values:array of integer;var f:(integer,integer)->integer;Writeln(values.Aggregate(f));end.");},"E_ARGUMENT");
    error([&]{run("begin var values:=Arr(1,2);var f:(integer,integer)->integer;Writeln(values.Aggregate(0,f,x->x));end.");},"E_ARGUMENT");
    for(const auto factory:{"Arr(1,2)","new integer[0]"})
        error([&]{run("begin var values:="+std::string(factory)+";var f:integer->string;Writeln(values.Aggregate(0,(acc,x)->acc+x,f));end.");},"E_ARGUMENT");
    for(const auto source:{
        "begin var result:=Arr(1,2).Aggregate(x->x);end.",
        "begin var result:=Arr(1,2).Aggregate((acc,x)->1.5);end.",
        "begin var result:=Arr(1,2).Aggregate(0,(acc,x)->acc+x,(x,i)->x);end.",
        "begin var result:=Arr(1,2).Aggregate(0,(acc,x)->acc+x,nil);end."})error([&]{abc::compile(source);},"E_TYPE");
    {
        const auto program=abc::compile("function Source:array of integer;begin Write('S');Result:=nil;end;function Seed:integer;begin Write('I');Result:=0;end;function FunctionValue:(integer,integer)->integer;begin Write('F');Result:=nil;end;function Selector:integer->string;begin Write('R');Result:=nil;end;begin var result:=Source.Aggregate(Seed,FunctionValue,Selector);end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");
        check(output.str()=="SIFR","Result-selector Aggregate must evaluate all argument expressions once before validation");
    }
    try{run("type A=array of integer;F=function(a,b:integer):integer;begin Writeln(default(A).Aggregate(default(F)));end.");check(false,"Expected zero-local Aggregate source failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && std::string(failure.what()).find("source")!=std::string::npos && !failure.russian.empty(),"Aggregate must validate the source when its helper starts at local zero");}
    {
        const auto program=abc::compile("function Finish(acc:integer):integer;begin while True do begin end;end;begin var empty:=new integer[0];Writeln(empty.Aggregate(7,(acc,x)->acc+x,Finish));end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"Aggregate result selector limits must apply even on empty input");
    }
    for(const auto operation:{"Prm","Cmb(2)","Cart(2)"})
        check(run("uses SF;begin var values:array of integer;var q:=values."+std::string(operation)+";Writeln(q.Take(0).Count);end.")=="0\n","Array combinatorics must defer nil source validation");
    for(const auto operation:{"Prm","Cmb(2)","Cart(2)"})
        error([&]{run("uses SF;begin var values:sequence of integer;var q:=values."+std::string(operation)+";end.");},"E_ARGUMENT");
    error([&]{run("uses SF;begin var value:string:=nil;var q:=value.Prm;end.");},"E_NIL");
    error([&]{run("uses SF;begin var values:array of integer;var q:=values.Cart(-1);Writeln(q.First);end.");},"E_RANGE");
    error([&]{run("uses SF;begin var empty:=new integer[0];Writeln(empty.Prm.ToArray);end.");},"E_BOUNDS");
    check(run("uses SF;begin var empty:=new integer[0];Writeln(empty.Prm.Take(1).Count);end.")=="1\n","Empty full permutation must yield before its later bounds failure");
    check(run("uses SF;begin var missing:sequence of integer;var empty:=new integer[0];Writeln(empty.Cart(missing).Any);Writeln(Arr(1).Cart(nil,(x,y:integer)->x+y).Take(0).Count);end.")=="False\n0\n","Cartesian must defer inner nil and support statically inferred nil sequence types");
    error([&]{run("uses SF;begin var missing:sequence of integer;Writeln(Arr(1).Cart(missing).Any);end.");},"E_NIL");
    for(const auto outer:{"Arr(1)","new integer[0]"})
        error([&]{run("uses SF;begin var func:(integer,integer)->integer;var q:="+std::string(outer)+".Cart(Arr(1),func);Writeln(q.Any);end.");},"E_ARGUMENT");
    {
        const auto program=abc::compile("uses SF;function Source:sequence of integer;begin Write('S');Result:=nil;end;function Width:integer;begin Write('W');Result:=2;end;begin var q:=Source.Prm(Width);end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");
        check(output.str()=="SW","SF combinatorics must evaluate width before eager sequence validation");
    }
    {
        const auto program=abc::compile("uses SF;begin Writeln(Iterate(1,x->x+1).Prm.Take(0).Count);end.");
        abc::ExecutionOptions options;options.instruction_limit=150;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"SF sequence combinatorics must materialize even before Take(0)");
    }
    for(const auto source:{
        "uses SF;begin var values:sequence of integer;var q:=values.DefIfE(7).Take(0);end.",
        "uses SF;begin var values:array of integer;var q:=values.DefIfE(7);end.",
        "uses SF;begin var value:string:=nil;var q:=value.DefIfE('x');end.",
        "begin var values:sequence of integer;var q:=values.DefaultIfEmpty;end."})error([&]{run(source);},"E_ARGUMENT");
    for(const auto source:{
        "uses SF;begin var q:=Arr(1,2).DefIfE;end.",
        "uses SF;begin var q:=Arr(1,2).DefIfE(1,2);end.",
        "uses SF;begin var q:=Arr(1,2).DefIfE(1.5);end.",
        "uses SF;begin var q:=Arr(1.0,2.0).DefIfE(1);end.",
        "uses SF;begin var q:=Arr(1,2).DefIfE(nil);end."})error([&]{abc::compile(source);},"E_TYPE");
    error([&]{abc::compile("uses SF;begin var q:=SF.DefIfE(Arr(1,2),7);end.");},"E_NAME");
    {
        const auto program=abc::compile("uses SF;function Source:sequence of integer;begin Write('S');Result:=nil;end;function Fallback:integer;begin Write('F');Result:=7;end;begin var q:=Source.DefIfE(Fallback);end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");
        check(output.str()=="SF","DefIfE must evaluate fallback before checking nil source");
    }
    check(run("uses SF;begin Writeln(Iterate(1,x->x+1).DefIfE(0).Take(0).Count);end.")=="0\n","DefIfE must keep nonempty sources lazy");
    error([&]{run("uses SF;begin var values:=new List<integer>(Arr(1));foreach var x in values.DefIfE(7) do values.Add(2);end.");},"E_MODIFIED");
    for(const auto name:{"Pr","Prln"}){
        for(const auto type:{"byte","shortint","smallint","word","longword","uint64","single"})
            error([&]{abc::compile("uses SF;begin var value:"+std::string(type)+";var result:=value."+name+";end.");},"E_TYPE");
        error([&]{abc::compile("uses SF;begin var value:=1;var result:=value."+std::string(name)+"(2);end.");},"E_TYPE");
        error([&]{abc::compile("begin var value:=1;var result:=value."+std::string(name)+";end.");});
    }
    for(const auto name:{"Pr","Prln"})
        error([&]{run("uses SF;begin var missing:sequence of integer;var q:=missing."+std::string(name)+";end.");},"E_NIL");
    error([&]{run("uses SF;begin var missing:array[,] of integer;var q:=missing.Pr;end.");},"E_NIL");
    for(const auto source:{
        "uses SF;begin var values:=Arr(1);var q:=values.Pr('|');end.",
        "uses SF;begin var values:=Arr(1);var q:=values.Prln('|');end.",
        "uses SF;begin var values:=new integer[1,1];var q:=values.Prln;end.",
        "uses SF;begin var values:=new real[1,1];var q:=values.Pr(4,2);end."})error([&]{abc::compile(source);},"E_TYPE");
    {
        const auto program=abc::compile("uses SF;begin Iterate(1,x->x+1).Pr;Writeln('done');end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(!output.str().empty() && output.str().find("done")==std::string::npos,"SF sequence printing must stream within instruction limits");
    }
    error([&]{run("uses SF;begin var missing:sequence of integer;missing.PL;end.");},"E_NIL");
    for(const auto source:{
        "uses SF;begin var callback:integer->integer;var empty:=new integer[0];empty.PL(callback);end.",
        "uses SF;begin var callback:integer->integer;Arr(1).PL(callback);end.",
        "uses SF;begin var missing:sequence of integer;missing.PL(x->x);end."})error([&]{run(source);},"E_ARGUMENT");
    for(const auto source:{
        "uses SF;begin Arr(1).PL((x,i)->x+i);end.",
        "uses SF;begin Arr(1).PL(x->begin Writeln(x);end);end.",
        "uses SF;begin Arr(1).PL(x->x,x->x);end."})error([&]{abc::compile(source);},"E_TYPE");
    {
        const auto program=abc::compile("uses SF;function Source:sequence of integer;begin Write('S');Result:=nil;end;function Callback:integer->integer;begin Write('F');Result:=nil;end;begin Source.PL(Callback);end.");
        std::istringstream input;std::ostringstream output;
        try{abc::execute(program,input,output);check(false,"Expected nil PL map source");}
        catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && std::string(failure.what()).find("source")!=std::string::npos && !failure.russian.empty(),"PL must validate source before map after evaluating arguments");}
        check(output.str()=="SF","PL must evaluate source and map factories once before validation");
    }
    {
        const auto program=abc::compile("uses SF;function MapValue(x:integer):integer;begin while True do begin end;end;begin Arr(1).PL(MapValue);Writeln('done');end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"SF.PL callback limits must precede output of the first element");
    }
    for(const auto name:{"Pr","Prln"})
        error([&]{run("uses SF;begin var missing:array of Object;SF."+std::string(name)+"(missing);end.");},"E_NIL");
    for(const auto source:{
        "uses SF;begin var result:=SF.Pr(7);end.",
        "uses SF;type StringAction=procedure(value:string);begin var action:StringAction:=SF.Prln;end.",
        "uses SF;type RefAction=procedure(var value:Object);begin var action:RefAction:=SF.Pr;end.",
        "uses SF;type IntegerAction=procedure(value:integer);begin var action:IntegerAction:=SF.Pr;end."})error([&]{abc::compile(source);},"E_TYPE");
    {
        const auto program=abc::compile("uses SF;type Item=class public function ToString:string;override;begin while True do begin end;end;end;begin var entry:=new Item;SF.Pr(entry);Writeln('done');end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"SF free output must retain virtual ToString instruction limits");
    }
    try{run("uses SF;begin\nSF.Pr(1);var missing:array of Object;\nSF.Pr(missing);end.");check(false,"Expected reused SF output helper failure");}
    catch(const abc::Error& failure){check(failure.code=="E_NIL" && failure.location.line==3 && !failure.russian.empty(),"Cached free SF output helpers must retain the current external error site");}
    for(const auto source:{
        "uses SF;type One=System.Tuple<integer>;begin var value:=new One(1);var result:=value.Pr;end.",
        "uses SF;begin var value:=(1,2,3,4,5,6);var result:=value.Pr;end.",
        "uses SF;begin var value:=(1,2);var result:=value.Pr(4);end.",
        "uses SF;begin var value:=(1,2);var result:=value.Prln(4);end."})error([&]{abc::compile(source);},"E_TYPE");
    {
        const auto program=abc::compile("uses SF;type Item=class public function ToString:string;override;begin while True do begin end;end;end;begin var entry:=new Item;var pair:=(entry,2);var same:=pair.Pr;Writeln('done');end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().find("done")==std::string::npos,"SF tuple printing must retain virtual ToString instruction limits");
    }
    error([&]{abc::compile("uses SF;type Choice=(FunI=2,FunR=4);begin end.");},"E_TYPE");
    for(const auto name:{"Min","Max"}){
        error([&]{run("begin var result:="+std::string(name)+"&<integer>();end.");},"E_ARGUMENT");
        for(const auto type:{"integer","string"}){
            error([&]{run("begin var result:="+std::string(name)+"&<"+type+">(new "+type+"[0]);end.");},"E_ARGUMENT");
            error([&]{run("begin var missing:array of "+std::string(type)+";var result:="+name+"&<"+type+">(missing);end.");},"E_NIL");
        }
        error([&]{abc::compile("begin var result:="+std::string(name)+"&<integer>(nil);end.");},"E_TYPE");
        error([&]{abc::compile("begin var result:="+std::string(name)+"&<integer,integer>(1,2);end.");},"E_TYPE");
    }
    error([&]{run("type Plain=record value:integer;end;begin var a,b:Plain;var result:=Min&<Plain>(a,b);end.");},"E_COMPARE");
    error([&]{run("type Values=set of integer;begin var first:Values:=[1];var second:Values:=[2];var result:=Min&<Values>(first,second);end.");},"E_COMPARE");
    check(run("type Values=set of integer;begin var first:Values:=[1];var same:=Min&<Values>(first);Writeln(same=first);end.")=="True\n","Single-value generic Min must return a known noncomparable value without invoking comparison");
    {
        const auto program=abc::compile("type Item=class(IComparable<Item>) public function CompareTo(other:Item):integer;begin while True do begin end;end;end;begin var first:=new Item;var second:=new Item;Writeln(Min&<Item>(first,second));end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"Generic Min must retain user CompareTo instruction limits");
    }
    try{run("begin\nWriteln(Min&<integer>(1,2));var missing:array of integer;\nWriteln(Min&<integer>(missing));end.");check(false,"Expected reused generic Min failure");}
    catch(const abc::Error& failure){check(failure.code=="E_NIL" && failure.location.line==3 && !failure.russian.empty(),"Cached generic Min helpers must retain the current external source site");}
    for(const auto name:{"Min","Max"}){
        error([&]{run("uses SF;begin var missing:(integer,integer);Writeln(missing."+std::string(name)+");end.");},"E_NIL");
        for(const auto source:{
            "uses SF;begin var value:=(1,2.0);Writeln(value.METHOD);end.",
            "uses SF;begin var value:=(Object(1),Object(2));Writeln(value.METHOD);end.",
            "uses SF;type Choice=(A,B);begin var value:=(A,B);Writeln(value.METHOD);end.",
            "uses SF;type Plain=record value:integer;end;begin var a,b:Plain;var value:=(a,b);Writeln(value.METHOD);end.",
            "uses SF;type One=System.Tuple<integer>;begin var value:=new One(1);Writeln(value.METHOD);end.",
            "uses SF;begin var value:=(1,2,3,4,5,6);Writeln(value.METHOD);end.",
            "uses SF;begin var value:=(1,2);Writeln(value.METHOD(3));end.",
            "uses SF;begin var value:=(1,2);Writeln(value.METHOD&<string>());end."}){
            std::string program=source;program.replace(program.find("METHOD"),6,name);error([&]{abc::compile(program);},"E_TYPE");
        }
        error([&]{abc::compile("begin var value:=(1,2);Writeln(value."+std::string(name)+");end.");});
        error([&]{abc::compile("uses SF;begin var value:=(1,2);Writeln(SF."+std::string(name)+"(value));end.");},"E_NAME");
    }
    {
        const auto program=abc::compile("uses SF;type Item=class(IComparable<Item>) public function CompareTo(other:Item):integer;begin while True do begin end;end;end;begin var first:=new Item;var second:=new Item;var pair:=(first,second);Writeln(pair.Min);end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"Tuple Min must retain user CompareTo instruction limits");
    }
    for(const auto name:{"Min","Max"}){
        error([&]{run("begin var missing:array of integer;Writeln(missing."+std::string(name)+");end.");},"E_NIL");
        error([&]{run("begin var empty:=new integer[0];Writeln(empty."+std::string(name)+");end.");},"E_BOUNDS");
        error([&]{run("begin var missing:string:=nil;var values:=Arr('abc',missing);Writeln(values."+std::string(name)+");end.");},"E_NIL");
        error([&]{abc::compile("begin var values:=Arr(1,2);Writeln(values."+std::string(name)+"&<real>());end.");},"E_TYPE");
    }
    {
        const auto program=abc::compile("type Item=class(IComparable<Item>) public function CompareTo(other:Item):integer;begin while True do begin end;end;end;begin var first:=new Item;var second:=new Item;var values:=Arr(first,second);Writeln(values.Min);end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"Array Min must retain user CompareTo instruction limits");
    }
    for(const auto name:{"Min","Max"}){
        error([&]{run("begin var missing:array of Object;Writeln(missing."+std::string(name)+");end.");},"E_ARGUMENT");
        error([&]{run("type Choice=(A,B);begin var empty:=new Choice[0];Writeln(empty."+std::string(name)+");end.");},"E_EMPTY");
        error([&]{run("type Plain=record value:integer;end;begin var empty:=new Plain[0];Writeln(empty."+std::string(name)+".value);end.");},"E_EMPTY");
        error([&]{run("type Plain=record value:integer;end;begin var a,b:Plain;var values:=Arr(a,b);Writeln(values."+std::string(name)+".value);end.");},"E_COMPARE");
        error([&]{run("type Plain=class end;begin var values:=Arr(new Plain,new Plain);Writeln(values."+std::string(name)+");end.");},"E_COMPARE");
    }
    {
        const auto program=abc::compile("uses System;type Item=class(IComparable) public function CompareTo(other:Object):integer;begin while True do begin end;end;end;begin var first:=new Item;var second:=new Item;var values:=Arr(first,second);Writeln(values.Min);end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"LINQ array Min must retain nongeneric CompareTo instruction limits");
    }
    for(const auto name:{"Order","OrderDescending","Ord","OrdD"}){
        error([&]{run("uses SF;begin var missing:sequence of integer;var query:=missing."+std::string(name)+";end.");},"E_ARGUMENT");
        error([&]{run("uses SF;type Plain=record value:integer;end;begin var entry:Plain;var items:=Arr(entry);var query:=items."+std::string(name)+";var all:=query.ToArray;end.");},"E_COMPARE");
        error([&]{abc::compile("uses SF;begin var values:=Arr(1,2);var query:=values."+std::string(name)+"(1);end.");},"E_TYPE");
        error([&]{abc::compile("uses SF;begin var values:=Arr(1,2);var query:=values."+std::string(name)+"&<real>();end.");},"E_TYPE");
    }
    for(const auto source:{"begin var values:=Arr(1,2);var query:=Order(values);end.","begin var values:=Arr(1,2);var query:=PABCSystem.Order(values);end.","uses SF;begin var values:=Arr(1,2);var query:=SF.Ord(values);end.","begin var values:=Arr(1,2);var query:=values.Ord;end."})error([&]{abc::compile(source);},"E_NAME");
    check(run("uses SF;begin Writeln(Ord('A'));end.")=="65\n","SF.Ord member extension must preserve the standard scalar Ord function");
    check(run("uses SF;type Plain=record value:integer;end;begin var entry:Plain;Writeln(Arr(entry).Ord.Take(0).Count);end.")=="0\n","Take(0) must skip buffering and comparison of a valid Order query");
    {
        const auto program=abc::compile("uses SF;type Item=class(IComparable<Item>) public function CompareTo(other:Item):integer;begin while True do begin end;end;end;begin var entry:=new Item;Writeln(Arr(entry).Ord.First);end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"Order must retain user CompareTo instruction limits, including singleton input");
    }
    {
        const auto program=abc::compile("uses SF;begin Writeln(Iterate(1,x->x+1).Ord.First);end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"Order must buffer the entire input under instruction limits before yielding");
    }
    {
        const auto program=abc::compile("begin Writeln(SeqFill(1000,1).Order.First);end.");
        abc::ExecutionOptions options;options.allocation_limit=64;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"Order buffers must respect allocation limits");
    }
    for(const auto code:{static_cast<std::size_t>(abc::SequenceSlice::order_ordinal),static_cast<std::size_t>(abc::SequenceSlice::default_if_empty),std::numeric_limits<std::size_t>::max()}){
        auto program=abc::compile("begin var query:=Seq(1).Order;end.");bool changed=false;
        for(auto& instruction:program.code)if(instruction.op==abc::Op::sequence_slice){instruction.operand=code;changed=true;}
        check(changed,"Order must use verified slicing metadata");error([&]{abc::verify(program);},"E_BYTECODE");
    }
    for(const auto name:{"Write","Writeln","Print","Println"})for(const auto prefix:{"","PABCSystem."})
        error([&]{run("begin var missing:array of Object;"+std::string(prefix)+name+"(missing);end.");},"E_NIL");
    {
        const auto program=abc::compile("type Item=class public function ToString:string;override;begin while True do begin end;end;end;begin var entry:=new Item;Writeln(Arr(Object(entry)));end.");
        abc::ExecutionOptions options;options.instruction_limit=100;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"Console params output must retain virtual ToString instruction limits");
    }
    try{run("begin\nWrite(Arr(Object(1)));var missing:array of Object;\nWrite(missing);end.");check(false,"Expected reused console helper nil failure");}
    catch(const abc::Error& failure){check(failure.code=="E_NIL" && failure.location.line==3 && !failure.russian.empty(),"Cached console output helpers must retain the current external source site");}
    error([]{run("uses SF;begin var missing:sequence of integer;missing.GrBy(x->x);end.");},"E_ARGUMENT");
    error([]{run("begin var missing:sequence of integer;missing.GroupBy(x->x);end.");},"E_ARGUMENT");
    error([]{run("begin var selector:integer->integer;Seq(1).GroupBy(selector);end.");},"E_ARGUMENT");
    error([]{run("begin var query:=Seq(1).GroupBy(x->1 div (x-1));query.GetEnumerator;end.");},"E_DIV_ZERO");
    error([]{run("begin var data:=new List<integer>;data.Add(1);var query:=data.GroupBy(x->begin data.Add(2);Result:=x;end);query.GetEnumerator;end.");},"E_MODIFIED");
    error([]{run("begin var cursor:=Seq(1).GroupBy(x->x).GetEnumerator;cursor.Reset;end.");},"E_NOT_SUPPORTED");
    error([]{(void)abc::compile("begin Seq(1).GroupBy(x->x,42);end.");},"E_TYPE");
    error([]{(void)abc::compile("begin Enumerable.GroupBy(Seq(1),x->x);end.");},"E_NAME");
    error([]{(void)abc::compile("uses System.Linq;begin Enumerable.GroupBy(Seq(1));end.");},"E_TYPE");
    for(const auto call:{"System.Linq.Enumerable.GroupBy&<integer,integer>(nil,selector)","System.Linq.Enumerable.GroupBy(nil,selector)","System.Linq.Enumerable.GroupBy&<integer,integer>(nil,selector,nil)"})
        error([&]{run(std::string("begin var selector:integer->integer:=x->x;")+call+";end.");},"E_ARGUMENT");
    {
        const auto program=abc::compile("function Factory:integer->integer;begin Write('F');Result:=x->x;end;begin System.Linq.Enumerable.GroupBy(nil,Factory());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");check(output.str()=="F","Static nil-source inference must retain one runtime selector factory evaluation");
    }
    error([]{(void)abc::compile("uses SF;begin Seq(1).GrBy(x->x,nil);end.");},"E_TYPE");
    for(const auto call:{"__InitModule__(1)","SF.__FinalizeModule__(1)","SF.__InitModule__&<integer>()"})
        error([&]{(void)abc::compile(std::string("uses SF;begin ")+call+";end.");},"E_TYPE");
    error([]{(void)abc::compile("begin SF.__InitModule__;end.");},"E_NAME");
    error([]{(void)abc::compile("uses SF;begin var callback:()->integer:=SF.__InitModule__;end.");},"E_TYPE");
    error([]{(void)abc::compile("begin EncodeLabels(Arr('aa'));end.");},"E_NAME");
    error([]{(void)abc::compile("begin IntsToLabels(Arr(1));end.");},"E_NAME");
    for(const auto call:{"ColumnSums","RowSums","ColumnMeans","RowMeans","ColumnVariances","RowVariances","ColumnStd","RowStd"}){
        error([&]{run("uses LinearAlgebraML;begin var missing:Matrix;missing."+std::string(call)+";end.");},"E_NIL");
        const auto program=abc::compile("uses LinearAlgebraML;begin var value:=new Matrix(100,100);Write('R');value."+std::string(call)+";end.");
        for(bool cancelled:{false,true}){abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000 : 400;std::istringstream input;std::ostringstream output;std::size_t polls=0;if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","Matrix moment loops must retain cancellation and instruction limits after construction");}
    }
    for(const auto call:{"ColumnMeans","ColumnVariances","ColumnStd","RowMeans","RowVariances","RowStd"}){
        try{run("uses LinearAlgebraML;begin var empty:=new Matrix(0,3);empty."+std::string(call)+";end.");check(false,"Expected empty Matrix moment failure");}
        catch(const abc::Error& failure){check(failure.code=="E_ML" && std::string(failure.what())=="Matrix is empty" && failure.russian=="Матрица пуста","Empty Matrix moments must retain the exact bilingual source error");}
    }
    for(const auto call:{"RowMeans","RowVariances","RowStd"})error([&]{run("uses LinearAlgebraML;begin var empty:=new Matrix(2,0);empty."+std::string(call)+";end.");},"E_ML");
    for(const auto statement:{"value.ColumnSums(1)","value.ColumnMeans(1)","value.ColumnVariances(1)","value.ColumnStd(1,2)","value.RowSums(1)","value.RowMeans(1)","value.RowVariances(1)","value.RowStd(1,2)"})
        error([&]{(void)abc::compile("uses LinearAlgebraML;begin var value:=new Matrix(1,1);"+std::string(statement)+";end.");},"E_TYPE");
    try{run("uses LinearAlgebraML;begin\nvar empty:=new Matrix(0,3);\nvar mean:()->Vector:=empty.ColumnMeans;\nmean();end.");check(false,"Expected saved Matrix moment failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ML" && failure.location.line==4 && !failure.russian.empty(),"Saved Matrix moments must retain their current external source site");}

    for(const auto call:{"ColumnMins","ColumnMaxs","RowMins","RowMaxs","RowArgMin(0)","RowArgMax(0)","RowMin(0)","RowMax(0)","ColumnArgMin(0)","ColumnArgMax(0)","ColumnMin(0)","ColumnMax(0)","RowSum(0)","RowMean(0)","RowVariance(0)","RowStd(0)","ColumnSum(0)","ColumnMean(0)","ColumnVariance(0)","ColumnStd(0)"}){
        error([&]{run("uses LinearAlgebraML;begin var missing:Matrix;missing."+std::string(call)+";end.");},"E_NIL");
        const auto program=abc::compile("uses LinearAlgebraML;begin var value:=new Matrix(100,100);Write('R');value."+std::string(call)+";end.");
        for(bool cancelled:{false,true}){abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000 : 400;std::istringstream input;std::ostringstream output;std::size_t polls=0;if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","Matrix extrema and indexed moment loops must retain cancellation and instruction limits");}
    }
    const std::string matrix_error_prefix="uses LinearAlgebraML;begin var noRows:=new Matrix(0,3);var noCols:=new Matrix(2,0);var regular:=new Matrix(2,2);";
    for(const auto call:{"noRows.ColumnMins","noRows.ColumnMaxs","noRows.RowMins","noCols.RowMins","noRows.RowMaxs","noCols.RowMaxs","noRows.RowArgMin(-1)","noCols.RowArgMin(-1)","noRows.RowArgMax(-1)","noCols.RowArgMax(-1)","noRows.ColumnArgMin(0)","noRows.ColumnArgMax(0)","noRows.RowSum(-1)"})error([&]{run(matrix_error_prefix+call+";end.");},"E_ML");
    for(const auto call:{"regular.RowArgMin(-1)","regular.RowArgMax(2)","noRows.ColumnArgMin(-1)","noCols.ColumnArgMin(0)","regular.ColumnArgMin(-1)","regular.ColumnArgMax(2)","noRows.ColumnArgMax(-1)","noCols.RowSum(-1)","regular.RowSum(2)"})error([&]{run(matrix_error_prefix+call+";end.");},"E_RANGE");
    for(const auto call:{"regular.ColumnSum(-1)","regular.ColumnMean(2)","regular.ColumnVariance(-1)","regular.ColumnStd(2)"})error([&]{run(matrix_error_prefix+call+";end.");},"E_BOUNDS");
    for(const auto statement:{"value.RowArgMin()","value.ColumnArgMax()","value.RowMin(1,2)","value.ColumnMax(1,2)","value.ColumnMins(0)","value.RowMaxs(0)","var bad:()->real:=value.RowStd","var bad:integer->Vector:=value.ColumnStd"})error([&]{(void)abc::compile("uses LinearAlgebraML;begin var value:=new Matrix(1,1);"+std::string(statement)+";end.");},"E_TYPE");
    try{run("uses LinearAlgebraML;begin\nvar empty:=new Matrix(0,3);\nvar minimum:integer->integer:=empty.ColumnArgMin;\nminimum(-1);end.");check(false,"Expected saved Matrix indexed failure");}
    catch(const abc::Error& failure){check(failure.code=="E_RANGE" && failure.location.line==4 && std::string(failure.what())=="Column index -1 out of range [0..3)" && failure.russian=="Индекс столбца -1 вне диапазона [0..3)","Saved Matrix indexed methods must retain exact bilingual messages and current source sites");}

    for(const auto call:{"IsSymmetric","IsSymmetric()","IsSymmetric(0)"})error([&]{run("uses LinearAlgebraML;begin var missing:Matrix;missing."+std::string(call)+";end.");},"E_NIL");
    error([]{run("uses LinearAlgebraML;begin var missing:Matrix;var saved:real->boolean:=missing.IsSymmetric;end.");},"E_ARGUMENT");
    for(const auto statement:{"var bad:()->boolean:=value.IsSymmetric","value.IsSymmetric(1,2)","value.IsSymmetric('aa')","value.GetRow()","value.RowSum()"})error([&]{(void)abc::compile("uses LinearAlgebraML;begin var value:=new Matrix(1,1);"+std::string(statement)+";end.");},"E_TYPE");
    for(const auto call:{"IsSymmetric","IsSymmetric(0)"}){
        const auto program=abc::compile("uses LinearAlgebraML;begin var value:=new Matrix(100,100);Write('R');value."+std::string(call)+";end.");
        for(bool cancelled:{false,true}){abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000 : 400;std::istringstream input;std::ostringstream output;std::size_t polls=0;if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","Matrix symmetry must retain cancellation and instruction limits inside upper-triangle loops");}
    }
    {
        const auto program=abc::compile("uses LinearAlgebraML;begin var value:=new Matrix(1,1);Writeln(value.IsSymmetric);end.");bool found=false;
        for(const auto& routine:program.routines)if(routine.name=="$stdlib.matrix.issymmetric"){
            found=true;check(routine.parameters.size()==2 && routine.parameters[1].type==abc::Type::real && routine.parameters[1].display_name=="tol" && routine.parameters[1].reflected_default && std::get<double>(*routine.parameters[1].reflected_default)==1e-12,"Native Matrix tolerance must retain its statically typed default metadata");
        }
        check(found,"Matrix symmetry must use a typed native routine");
    }

    error([]{(void)abc::compile("function Sum(params values:array of integer):integer:=values.Length;begin Sum(nil);end.");},"E_TYPE");
    error([]{(void)abc::compile("type Ints=array of integer;Packed=function(params values:Ints):Ints;Counter=class public function Copy(values:Ints):Ints:=values;end;begin var instance:=new Counter;var select:Packed:=instance.Copy;select(1,2);end.");},"E_TYPE");
    const std::string matrix_selection_prefix="uses LinearAlgebraML;begin var value:=new Matrix(2,2);var empty:=new Matrix(0,2);var zeroCols:=new Matrix(2,0);var missingIndices:array of integer;var missingSequence:sequence of integer;";
    for(const auto call:{"value.Cols(missingIndices)","value.TakeRows(nil)","value.TakeRows(missingSequence)"})error([&]{run(matrix_selection_prefix+call+";end.");},"E_ARGUMENT");
    for(const auto call:{"empty.TakeRows(new integer[0])","empty.TakeRows(Arr(0))"})error([&]{run(matrix_selection_prefix+call+";end.");},"E_ML");
    for(const auto call:{"zeroCols.TakeRows(Arr(-1))","value.TakeRows(Arr(0,2))","value.Cols(-1)","value.Cols(0,2)"})error([&]{run(matrix_selection_prefix+call+";end.");},"E_RANGE");
    for(const auto call:{"Print","Println","Cols()","TakeRows(Arr(0))","TakeRows(Seq(0))"})error([&]{run("uses LinearAlgebraML;begin var missing:Matrix;missing."+std::string(call)+";end.");},"E_NIL");
    for(const auto statement:{"value.Cols(nil)","var plain:Indices->Vectors:=value.Cols;plain(Arr(0))","value.Cols(0.5)","value.TakeRows(1)","value.Print(1)","value.Println(1)","value.TakeRows(Arr(1.0,2.0))","var bad:()->Matrix:=value.TakeRows"})error([&]{(void)abc::compile("uses LinearAlgebraML;type Indices=array of integer;Vectors=array of Vector;begin var value:=new Matrix(1,1);"+std::string(statement)+";end.");},"E_TYPE");
    for(const auto call:{"Cols(0)","TakeRows(Arr(0))","TakeRows(Seq(0))"}){
        const auto program=abc::compile("uses LinearAlgebraML;begin var value:=new Matrix(100,100);Write('R');value."+std::string(call)+";end.");
        for(bool cancelled:{false,true}){abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000 : 400;std::istringstream input;std::ostringstream output;std::size_t polls=0;if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","Matrix selection must retain limits and cancellation inside typed copying");}
    }
    for(const auto call:{"Print","Println"}){
        const auto program=abc::compile("uses LinearAlgebraML;begin var value:=new Matrix(100,100);Write('R');value."+std::string(call)+";end.");
        for(bool cancelled:{false,true}){abc::ExecutionOptions options;options.instruction_limit=cancelled ? 1000000 : 400;std::istringstream input;std::ostringstream output;std::size_t polls=0;if(cancelled)options.cancelled=[&]{return output.str().starts_with("R") && ++polls>=4;};error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str().starts_with("R"),"Matrix printing must retain limits and cancellation inside native formatting");}
    }
    {
        const auto program=abc::compile("uses LinearAlgebraML;function Mark(i:integer):integer;begin Write(i);Result:=i;end;begin var empty:=new Matrix(0,1);empty.TakeRows(Seq(1,0).Select(Mark));end.");std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ML");check(output.str()=="10","TakeRows must finish source enumeration before rejecting empty rows");
    }
    try{run("uses LinearAlgebraML;type Indices=array of integer;begin\nvar value:=new Matrix(1,1);\nvar select:Indices->Matrix:=value.TakeRows;\nselect(Arr(-1));end.");check(false,"Expected saved Matrix selection failure");}
    catch(const abc::Error& failure){check(failure.code=="E_RANGE" && failure.location.line==4 && std::string(failure.what())=="Row index -1 out of range [0..1)" && failure.russian=="Индекс строки -1 вне диапазона [0..1)","Saved Matrix selection must retain exact bilingual errors and the current source site");}

    {
        const auto program=abc::compile("uses LinearAlgebraML;function Tolerance:real;begin Write('T');Result:=0;end;function Iterations:integer;begin Write('M');Result:=0;end;begin var nonfinite:=new Matrix(2,2);nonfinite[0,1]:=real.NaN;nonfinite.EigenSymmetric(Tolerance(),Iterations());end.");std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");check(output.str()=="TM","EigenSymmetric must evaluate both argument factories before finite validation");
    }
    for(unsigned sample=0;sample<3;++sample){
        const auto setup=sample==0 ? "var value:=new Matrix(2,2);value[0,0]:=1e308;value[0,1]:=1e308;value[1,0]:=1e308;value[1,1]:=1e308;" : sample==1 ? "var value:=new Matrix(3,3);value[0,0]:=-1e308;value[1,1]:=1e308;value[0,1]:=1e308;value[1,0]:=1e308;value[0,2]:=1;value[2,0]:=1;value[1,2]:=1;value[2,1]:=1;" : "var value:=new Matrix(3,3);value[0,0]:=4;value[0,1]:=1;value[0,2]:=1;value[1,0]:=1;value[1,1]:=3;value[2,0]:=1;value[2,2]:=2;";
        const auto count=sample==1 ? "4" : "1",off=sample==0 ? "Infinity" : sample==1 ? "NaN" : "1.4142135623731";
        try{run("uses LinearAlgebraML;begin "+std::string(setup)+"value.EigenSymmetric(1e-12,"+count+");end.");check(false,"Expected a source nonconvergence edge case");}
        catch(const abc::Error& failure){check(failure.code=="E_ML" && std::string(failure.what())=="EigenSymmetric did not converge in "+std::string(count)+" iterations (off="+off+", tol=1E-12)" && failure.russian=="EigenSymmetric: не сошлось за "+std::string(count)+" итераций (off="+off+", tol=1E-12)","EigenSymmetric convergence diagnostics must retain source PABC general formatting for finite, Infinity and NaN norms");}
    }
    const std::string eigen_prefix="uses LinearAlgebraML;begin var nonsquare:=new Matrix(1,2);var nonfinite:=new Matrix(2,2);nonfinite[0,1]:=real.NaN;var value:=Matrix.Identity(2);var asymmetric:=new Matrix(2,2);asymmetric[0,1]:=1;var pair:=new Matrix(2,2);pair[0,0]:=2;pair[0,1]:=1;pair[1,0]:=1;pair[1,1]:=2;var empty:=new Matrix(0,0);var one:=new Matrix(1,1);";
    for(const auto call:{"nonsquare.EigenSymmetric(0,0)","nonfinite.EigenSymmetric(0,0)","asymmetric.EigenSymmetric"})error([&]{run(eigen_prefix+call+";end.");},"E_ARGUMENT");
    for(const auto call:{"value.EigenSymmetric(0)","value.EigenSymmetric(-1)","value.EigenSymmetric(real.NaN)","value.EigenSymmetric(1e-12,0)","value.EigenSymmetric(1e-12,-1)","empty.EigenSymmetric(real.NaN)","one.EigenSymmetric(real.NaN)"})error([&]{run(eigen_prefix+call+";end.");},"E_RANGE");
    try{run(eigen_prefix+"pair.EigenSymmetric(1e-12,1);end.");check(false,"Expected the original last-iteration convergence error");}
    catch(const abc::Error& failure){check(failure.code=="E_ML" && std::string(failure.what())=="EigenSymmetric did not converge in 1 iterations (off=1, tol=1E-12)" && failure.russian=="EigenSymmetric: не сошлось за 1 итераций (off=1, tol=1E-12)","EigenSymmetric must retain the exact bilingual source convergence error and pre-rotation off norm");}
    try{run(eigen_prefix+"nonfinite.EigenSymmetric(0,0);end.");check(false,"Expected finite validation before invalid options");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && std::string(failure.what())=="Matrix contains NaN or Infinity at [0,1]" && failure.russian=="Матрица содержит NaN или Infinity в позиции [0,1]","EigenSymmetric must retain the first row-major nonfinite coordinate and bilingual message");}
    error([]{run("uses LinearAlgebraML;begin var missing:Matrix;missing.EigenSymmetric;end.");},"E_NIL");
    error([]{run("uses LinearAlgebraML;begin var missing:Matrix;var saved:(real,integer)->(Vector,Matrix):=missing.EigenSymmetric;end.");},"E_ARGUMENT");
    for(const auto statement:{"value.EigenSymmetric(1,2,3)","value.EigenSymmetric('aa')","value.EigenSymmetric(1e-12,1.5)","var bad:()->(Vector,Matrix):=value.EigenSymmetric","var bad:real->(Vector,Matrix):=value.EigenSymmetric","var bad:(real,integer)->Matrix:=value.EigenSymmetric"})error([&]{(void)abc::compile("uses LinearAlgebraML;begin var value:=new Matrix(1,1);"+std::string(statement)+";end.");},"E_TYPE");
    for(bool dense:{false,true}){
        const auto source=dense ? "uses LinearAlgebraML;begin var value:=new Matrix(3,3);value[0,0]:=4;value[0,1]:=1;value[0,2]:=1;value[1,0]:=1;value[1,1]:=3;value[2,0]:=1;value[2,2]:=2;Write('R');value.EigenSymmetric;end." : "uses LinearAlgebraML;begin var value:=new Matrix(20,20);Write('R');value.EigenSymmetric;end.";
        const auto program=abc::compile(source);
        for(bool cancelled:{false,true}){abc::ExecutionOptions options;options.instruction_limit=cancelled ? 100000 : dense ? 4000 : 400;std::istringstream input;std::ostringstream output;std::size_t polls=0;if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=(dense ? 800U : 80U);};error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","EigenSymmetric must retain limits and cancellation inside finite validation and Jacobi work");}
    }
    {
        const auto program=abc::compile("uses LinearAlgebraML;begin var value:=new Matrix(20,20);Write('R');value.EigenSymmetric;end.");abc::ExecutionOptions options;options.allocation_limit=1000;std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str()=="R","EigenSymmetric must account for independent matrix allocations after construction");
    }
    try{run("uses LinearAlgebraML;begin\nvar value:=new Matrix(2,2);value[0,0]:=2;value[0,1]:=1;value[1,0]:=1;value[1,1]:=2;\nvar saved:(real,integer)->(Vector,Matrix):=value.EigenSymmetric;\nsaved(1e-12,1);end.");check(false,"Expected a saved spectral convergence failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ML" && failure.location.line==4 && !failure.russian.empty(),"Saved EigenSymmetric must retain its external invocation source site");}
    {
        const auto program=abc::compile("uses LinearAlgebraML;begin var value:=Matrix.Identity(1);value.EigenSymmetric;end.");bool found=false;
        for(const auto& routine:program.routines)if(routine.name=="$stdlib.matrix.eigensymmetric"){
            found=true;check(routine.parameters.size()==3 && routine.parameters[1].type==abc::Type::real && routine.parameters[1].display_name=="tol" && routine.parameters[1].reflected_default && std::get<double>(*routine.parameters[1].reflected_default)==1e-12 && routine.parameters[2].type==abc::Type::integer && routine.parameters[2].display_name=="maxIter" && routine.parameters[2].reflected_default && std::get<std::int32_t>(*routine.parameters[2].reflected_default)==100,"EigenSymmetric must retain both typed source defaults and parameter names");
        }
        check(found,"Expected a statically typed native EigenSymmetric routine");
    }

    error([]{run("uses LinearAlgebraML;begin Matrix.Identity(-1);end.");},"E_RANGE");
    error([]{run("uses LinearAlgebraML;begin Matrix.OuterProduct(nil,new Vector(1));end.");},"E_ARGUMENT");
    error([]{run("uses LinearAlgebraML;begin Matrix.OuterProduct(new Vector(1),nil);end.");},"E_ARGUMENT");
    error([]{run("uses LinearAlgebraML;begin var value:=new Matrix(0,3);value.FrobeniusNorm;end.");},"E_ML");
    error([]{run("uses LinearAlgebraML;begin var value:=new Matrix(1,2);value.AddScaledIdentity(1);end.");},"E_ARGUMENT");
    for(const auto call:{"FrobeniusNorm","AddScaledIdentity(1)"})error([&]{run("uses LinearAlgebraML;begin var value:Matrix;value."+std::string(call)+";end.");},"E_NIL");
    for(const auto statement:{"Matrix.Identity()","Matrix.Identity(1,2)","Matrix.OuterProduct(1,2)","value.FrobeniusNorm(1)","value.AddScaledIdentity()"})
        error([&]{(void)abc::compile("uses LinearAlgebraML;begin var value:=new Matrix(1,1);"+std::string(statement)+";end.");},"E_TYPE");
    for(const auto statement:{"Matrix.Identity(100)","Matrix.OuterProduct(vectorValue,vectorValue)","value.FrobeniusNorm","value.AddScaledIdentity(1)"})for(bool cancelled:{false,true}){
        const auto program=abc::compile("uses LinearAlgebraML;begin var value:=new Matrix(100,100);var vectorValue:=new Vector(100);Write('R');"+std::string(statement)+";end.");
        abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000 : 400;std::istringstream input;std::ostringstream output;std::size_t polls=0;
        if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
        error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","Matrix factories and norms must retain limits inside native typed element loops");
    }
    try{run("uses LinearAlgebraML;begin\nvar factory:integer->Matrix:=Matrix.Identity;\nvar other:=factory(1);\nfactory(-1);end.");check(false,"Expected saved Matrix factory failure");}
    catch(const abc::Error& failure){check(failure.code=="E_RANGE" && failure.location.line==4 && !failure.russian.empty(),"Saved Matrix static factories must retain the current external source site");}
    for(const auto expression:{"a+b","a-b","a*c","a*vectorValue"})
        error([&]{run("uses LinearAlgebraML;begin var a:=new Matrix(2,2);var b:=new Matrix(1,2);var c:=new Matrix(1,3);var vectorValue:=new Vector(3);var result:="+std::string(expression)+";end.");},"E_ML_DIMENSION");
    for(const auto statement:{"a+=b","a-=b"})error([&]{run("uses LinearAlgebraML;begin var a:=new Matrix(2,2);var b:=new Matrix(1,2);"+std::string(statement)+";end.");},"E_ML_DIMENSION");
    for(const auto expression:{"a*nil","missing+a","missing-a","missing*a","a*missing","missing*2","2*missing"})
        error([&]{run("uses LinearAlgebraML;begin var a:=new Matrix(1,1);var missing:Matrix;var result:="+std::string(expression)+";end.");},"E_NIL");
    error([]{run("uses LinearAlgebraML;begin var missing:Matrix;missing.Transpose;end.");},"E_NIL");
    for(const auto kind:{"byte","shortint","word","smallint","longword","int64","uint64","single"})
        error([&]{(void)abc::compile("uses LinearAlgebraML;begin var a:=new Matrix(1,1);var value:"+std::string(kind)+":=2;var result:=value*a;end.");},"E_TYPE");
    for(const auto statement:{"var result:=a+1","var result:=a-1","var result:=a/2","var result:=2/a","a*=a","a+=1","a-=1","a.Transpose(1)","var result:='prefix'+a"})
        error([&]{(void)abc::compile("uses LinearAlgebraML;begin var a:=new Matrix(1,1);"+std::string(statement)+";end.");},"E_TYPE");
    error([]{(void)abc::compile("uses LinearAlgebraML;begin var a:=new real[1,1];var v:=new Vector(1);var result:=a*v;end.");},"E_TYPE");
    {
        const auto program=abc::compile("uses LinearAlgebraML;begin var a:=new Matrix(1,1);var result:=a*nil;if False then Writeln(result.RowCount);end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_NIL");check(output.str().empty(),"Matrix * nil must have statically known Matrix result and fail before output");
    }
    for(const auto statement:{"a.Transpose","var result:=a+a","var result:=a*a","var result:=a*vectorValue","var result:=a*2","a+=a","a*=2"})for(bool cancelled:{false,true}){
        const auto program=abc::compile("uses LinearAlgebraML;begin var a:=new Matrix(20,20);var vectorValue:=new Vector(20);Write('R');"+std::string(statement)+";end.");
        abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000 : 400;std::istringstream input;std::ostringstream output;std::size_t polls=0;
        if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
        error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","Matrix arithmetic must retain limits inside native typed element loops");
    }
    try{run("uses LinearAlgebraML;begin\nvar a:=new Matrix(2,2);\nvar b:=new Matrix(1,2);\nvar result:=a+b;end.");check(false,"Expected Matrix dimension failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ML_DIMENSION" && failure.location.line==4 && std::string(failure.what())=="Matrix size mismatch: 2x2 vs 1x2" && failure.russian=="Несоответствие размеров матриц: 2x2 и 1x2","Matrix arithmetic must preserve exact bilingual dimension messages and external call sites");}
    for(const auto call:{"RowToArray(-1)","Row(2)","Col(3)","GetRow(-1)","GetCol(3)"})
        error([&]{run("uses LinearAlgebraML;begin var value:=new Matrix(2,3);value."+std::string(call)+";end.");},"E_RANGE");
    for(const auto call:{"RowToArray(0)","Row(0)","Col(0)","GetRow(0)","GetCol(0)","Head(0)","RowSlice(-1,0)","RowSlice(0,-1)","RowSlice(0,0)"})
        error([&]{run("uses LinearAlgebraML;begin var value:Matrix;value."+std::string(call)+";end.");},"E_NIL");
    for(const auto call:{"Head(-1)","Head(3)","RowSlice(-1,0)","RowSlice(0,-1)","RowSlice(1,2)"})
        error([&]{run("uses LinearAlgebraML;begin var value:=new Matrix(2,3);value."+std::string(call)+";end.");},"E_ARGUMENT");
    error([]{run("uses LinearAlgebraML;begin var value:=new Matrix(2,3);value.RowSlice(MaxInt,1);end.");},"E_BOUNDS");
    for(const auto call:{"Row()","Col(1,2)","GetRow('bad')","GetCol(1,2)","Head(1,2)","RowSlice(1)"})
        error([&]{(void)abc::compile("uses LinearAlgebraML;begin var value:=new Matrix(2,3);value."+std::string(call)+";end.");},"E_TYPE");
    for(const auto call:{"GetRow(0)","GetCol(0)","Head(1)","RowSlice(0,1)"})for(bool cancelled:{false,true}){
        const auto program=abc::compile("uses LinearAlgebraML;begin var value:=new Matrix(100,100);Write('R');value."+std::string(call)+";end.");
        abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000 : 400;std::istringstream input;std::ostringstream output;std::size_t polls=0;
        if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
        error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","Matrix line and slice copying must retain cancellation and instruction limits");
    }
    try{run("uses LinearAlgebraML;begin\nvar value:=new Matrix(2,3);\nvar row:integer->Vector:=value.GetRow;\nrow(-1);end.");check(false,"Expected saved Matrix row failure");}
    catch(const abc::Error& failure){check(failure.code=="E_RANGE" && failure.location.line==4 && std::string(failure.what())=="Row index -1 out of range [0..2)" && failure.russian=="Индекс строки -1 вне диапазона [0..2)","Saved Matrix line methods must retain exact bilingual bounds and the external source site");}
    {
        const std::string prefix="uses LinearAlgebraML;type RealRow=array of real;IntRow=array of integer;begin var realMissing:array of RealRow;var integerMissing:array of IntRow;var rectangularMissing:array[,] of real;var vectorsMissing:array of Vector;";
        for(const auto source:{"realMissing","integerMissing","rectangularMissing","vectorsMissing","new IntRow[1]"})error([&]{run(prefix+"var result:Matrix:="+source+";end.");},"E_ARGUMENT");
        error([&]{run(prefix+"var result:Matrix:=new RealRow[1];end.");},"E_NIL");
        for(const auto source:{"new RealRow[0]","new IntRow[0]"})error([&]{run(prefix+"var result:Matrix:="+source+";end.");},"E_EMPTY");
    }
    error([]{run("uses LinearAlgebraML;begin var source:Object:=new real[1,1];var value:=Matrix(source);end.");},"E_CAST");
    for(const auto statement:{"var value:Matrix:=new integer[1,1]","var value:Matrix:=Arr(1.0,2.0)","var value:=new Matrix(Arr(Arr(1),Arr(2)))","var value:Matrix:=new ByteRow[1]"})
        error([&]{(void)abc::compile("uses LinearAlgebraML;type ByteRow=array of byte;begin "+std::string(statement)+";end.");},"E_TYPE");
    error([]{(void)abc::compile("uses LinearAlgebraML;procedure Keep(var value:Matrix);begin end;begin var source:=new real[1,1];Keep(source);end.");},"E_TYPE");
    for(bool cancelled:{false,true}){
        const auto program=abc::compile("uses LinearAlgebraML;begin var row:=new integer[100];var rows:=Arr(row,row);Write('R');var value:Matrix:=rows;end.");
        abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000 : 400;std::istringstream input;std::ostringstream output;std::size_t polls=0;
        if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
        error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","Jagged Matrix conversions must retain limits inside numeric row conversion");
    }
    try{run("uses LinearAlgebraML;type Row=array of integer;begin\nvar missing:array of Row;\nvar other:Matrix:=Arr(Arr(1),Arr(2));\nvar value:Matrix:=missing;end.");check(false,"Expected cached Matrix conversion failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==4 && !failure.russian.empty(),"Cached Matrix conversion helpers must retain the current external source site");}
    for(const auto expression:{"new Matrix(-1,0)","new Matrix(0,-1)"})error([&]{run("uses LinearAlgebraML;begin var result:="+std::string(expression)+";end.");},"E_RANGE");
    for(const auto expression:{"new Matrix(missingData)","new Matrix(missingRows)","new Matrix(new Vector[0])","new Matrix(new Vector[1])","new Matrix(Arr(new Vector(0)))","new Matrix(Arr(new Vector(1),missingVector))","new Matrix(Arr(new Vector(1),new Vector(2)))"})
        error([&]{run("uses LinearAlgebraML;begin var missingData:array[,] of real;var missingRows:array of Vector;var missingVector:Vector;var result:="+std::string(expression)+";end.");},"E_ARGUMENT");
    for(const auto statement:{"var result:=new Matrix","var result:=new Matrix(1)","var result:=new Matrix(nil)","var result:=new Matrix(new integer[1,1])","value.RowCount:=3","value.ColCount:=3","value.Data:=new real[1,1]","value[0]:=1","value[0,0,0]:=1"})
        error([&]{(void)abc::compile("uses LinearAlgebraML;begin var value:=new Matrix(1,1);"+std::string(statement)+";end.");},"E_TYPE");
    for(const auto expression:{"value[-1,0]","value[0,2]"})error([&]{run("uses LinearAlgebraML;begin var value:=new Matrix(1,1);Writeln("+std::string(expression)+");end.");},"E_BOUNDS");
    for(const auto expression:{"value.RowCount","value.ColCount","value.Data","value.Clone","value.ToArray2D","value.ToString","value[0,0]"})
        error([&]{run("uses LinearAlgebraML;begin var value:Matrix;Writeln("+std::string(expression)+");end.");},"E_NIL");
    for(bool cancelled:{false,true}){
        const auto program=abc::compile("uses LinearAlgebraML;begin var row:=new Vector(100);var rows:=Arr(row,row);Write('R');var value:=new Matrix(rows);end.");
        abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000 : 400;std::istringstream input;std::ostringstream output;std::size_t polls=0;
        if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
        error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","Matrix row copying must retain cancellation and instruction limits after input construction");
    }
    for(const auto call:{"value.ToString('bad')","value.ToString(nil)","value.ToString(1,2)","var format:boolean->string:=value.ToString"})
        error([&]{(void)abc::compile("uses LinearAlgebraML;begin var value:=new Vector(1);"+std::string(call)+";end.");},"E_TYPE");
    error([]{run("uses LinearAlgebraML;begin var missing:Vector;missing.ToString(1);end.");},"E_NIL");
    try{run("uses LinearAlgebraML;begin\nvar missing:Vector;\nvar format:integer->string:=missing.ToString;\nWriteln(format(1));end.");check(false,"Expected saved Vector precision nil failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==3 && !failure.russian.empty(),"A nil Vector precision delegate must fail at capture, at the external source site");}
    for(bool cancelled:{false,true}){
        const auto program=abc::compile("uses LinearAlgebraML;begin var value:=new Vector(100);Write('R');value.ToString(99);end.");
        abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000 : 400;std::istringstream input;std::ostringstream output;std::size_t polls=0;
        if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
        error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","Vector precision formatting must retain limits inside the element loop");
    }
    for(const auto operation:{"one+two","one-two"})error([&]{run("uses LinearAlgebraML;begin var one:=new Vector(1);var two:=new Vector(2);var result:="+std::string(operation)+";end.");},"E_ARGUMENT");
    for(const auto operation:{"one+=two","one-=two"})error([&]{run("uses LinearAlgebraML;begin var one:=new Vector(1);var two:=new Vector(2);"+std::string(operation)+";end.");},"E_ARGUMENT");
    for(const auto operation:{"one/0.0","missing/0.0"})error([&]{run("uses LinearAlgebraML;begin var one:=new Vector(1);var missing:Vector;var result:="+std::string(operation)+";end.");},"E_DIV_ZERO");
    for(const auto operation:{"missing/1.0","one+missing","missing+1.0"})error([&]{run("uses LinearAlgebraML;begin var one:=new Vector(1);var missing:Vector;var result:="+std::string(operation)+";end.");},"E_NIL");
    error([]{run("uses LinearAlgebraML;begin var missing:Vector;missing*=2;end.");},"E_NIL");
    try{run("uses LinearAlgebraML;begin\nvar one:=new Vector(1);\nvar two:=new Vector(2);\nvar result:=one+two;end.");check(false,"Expected Vector operator length failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==4 && std::string(failure.what())=="Vector length mismatch: 1 vs 2" && failure.russian=="Несоответствие длины векторов: 1 и 2","Vector operators must retain exact bilingual diagnostics and the external source location");}
    try{run("uses LinearAlgebraML;begin var missing:Vector;var result:=missing/0;end.");check(false,"Expected Vector divisor failure");}
    catch(const abc::Error& failure){check(failure.code=="E_DIV_ZERO" && std::string(failure.what())=="Division by zero in Vector / scalar" && failure.russian=="Деление на ноль при делении вектора на скаляр","Vector division must validate zero before the nil receiver with exact bilingual messages");}
    for(const auto statement:{"value+=1","value/=2","value-=1","value*=value","var x:=value*value","var x:=1-value","var x:=value-1","var x:=1/value"})
        error([&]{(void)abc::compile("uses LinearAlgebraML;begin var value:=new Vector(1);"+std::string(statement)+";end.");},"E_TYPE");
    for(const auto statement:{"var result:=value+value","var result:=value*2","var result:=value/2","value+=value","value-=value","value*=2"})for(bool cancelled:{false,true}){
        const auto program=abc::compile("uses LinearAlgebraML;begin var value:=new Vector(100);Write('R');"+std::string(statement)+";end.");
        abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000 : 400;std::istringstream input;std::ostringstream output;std::size_t polls=0;
        if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=40;};
        error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","Vector operators must retain limits inside native element loops");
    }
    for(const auto name:{"Normalize","Normalized","Print","Println"}){
        error([&]{run("uses LinearAlgebraML;begin var missing:Vector;missing."+std::string(name)+";end.");},"E_NIL");
        error([&]{(void)abc::compile("uses LinearAlgebraML;begin var value:=new Vector(1);value."+std::string(name)+"(1);end.");},"E_TYPE");
    }
    for(const auto name:{"Normalize","Normalized"})for(bool cancelled:{false,true}){
        const auto program=abc::compile("uses LinearAlgebraML;begin var value:=new Vector(100);Write('R');value."+std::string(name)+";end.");
        abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000 : 400;std::istringstream input;std::ostringstream output;std::size_t polls=0;
        if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=40;};
        error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","Normalization limits must trigger after construction inside native work");
    }
    error([]{(void)abc::compile("uses LinearAlgebraML;begin var value:=new Vector(1);var action:()->Vector:=value.Print;end.");},"E_TYPE");
    for(const auto name:{"Mean","Average"})error([&]{run("uses LinearAlgebraML;begin var value:=new Vector(0);value."+std::string(name)+";end.");},"E_ARGUMENT");
    for(const auto name:{"Min","Max"})error([&]{run("uses LinearAlgebraML;begin var value:=new Vector(0);value."+std::string(name)+";end.");},"E_BOUNDS");
    for(const auto name:{"Sum","Mean","Average","Norm2","Norm","Min","Max"})
        error([&]{run("uses LinearAlgebraML;begin var missing:Vector;missing."+std::string(name)+";end.");},"E_NIL");
    error([]{run("uses LinearAlgebraML;begin var value:=new Vector(1);value.Dot(nil);end.");},"E_NIL");
    error([]{run("uses LinearAlgebraML;begin var value:=new Vector(1);value.Dot(new Vector(2));end.");},"E_ML_DIMENSION");
    for(const auto statement:{"value.Dot(1)","value.Sum(1)","value.Norm(1)"})
        error([&]{(void)abc::compile("uses LinearAlgebraML;begin var value:=new Vector(1);"+std::string(statement)+";end.");},"E_TYPE");
    for(const auto statement:{"value.Sum","value.Dot(value)","value.Norm2","value.Min","value.Max"})for(bool cancelled:{false,true}){
        const auto program=abc::compile("uses LinearAlgebraML;begin var value:=new Vector(100);Write('R');"+std::string(statement)+";end.");
        abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000 : 200;std::istringstream input;std::ostringstream output;std::size_t polls=0;
        if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=40;};
        error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","Vector numeric limits must trigger after construction inside numeric work");
    }
    try{run("uses LinearAlgebraML;begin\nvar value:=new Vector(0);\nvar mean:()->real:=value.Mean;\nWriteln(mean());end.");check(false,"Expected saved Vector mean failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==4 && !failure.russian.empty(),"Saved numeric Vector methods must report the external invocation site");}
    for(const auto name:{"Sqrt","Exp","Ln","Abs"}){
        error([&]{run("uses LinearAlgebraML;begin var missing:Vector;missing."+std::string(name)+";end.");},"E_NIL");
        error([&]{(void)abc::compile("uses LinearAlgebraML;begin var value:=new Vector(1);value."+std::string(name)+"(1);end.");},"E_TYPE");
    }
    error([]{run("begin Writeln(Round(Sqrt(-1)));end.");},"E_OVERFLOW");
    error([]{run("begin Writeln(Trunc(Exp(1000)));end.");},"E_OVERFLOW");
    for(const auto call:{"value.Apply(nil)","value.SubvectorBy(nil)"})
        error([&]{run("uses LinearAlgebraML;begin var value:=new Vector(Arr(1,2));"+std::string(call)+";end.");},"E_NIL");
    error([]{run("uses LinearAlgebraML;begin var value:=new Vector(Arr(1,2));value.SubvectorBy(Arr(-1));end.");},"E_BOUNDS");
    error([]{run("uses LinearAlgebraML;begin var value:=new Vector(Arr(1,2));var predicate:real->boolean;var query:=value.Indices(predicate);query.ToArray;end.");},"E_NIL");
    error([]{run("uses LinearAlgebraML;begin var value:Vector;var predicate:real->boolean;value.Indices(predicate);end.");},"E_NIL");
    check(run("uses LinearAlgebraML;begin var value:=new Vector(0);var predicate:real->boolean;Writeln(value.Indices(predicate).ToArray.Length);end.")=="0\n","Empty Vector indices must not invoke a nil predicate");
    for(const auto statement:{"value.Apply(x->true)","value.Indices((x,i,j)->true)","value.SubvectorBy(Arr(1.0))"})
        error([&]{(void)abc::compile("uses LinearAlgebraML;begin var value:=new Vector(1);"+std::string(statement)+";end.");},"E_TYPE");
    for(bool indexed:{false,true})for(bool cancelled:{false,true}){
        const auto callback=indexed ? "value.Indices(x->begin Write('C');while True do begin end;Result:=true;end).ToArray" : "value.Apply(x->begin Write('C');while True do begin end;Result:=x;end)";
        const auto program=abc::compile("uses LinearAlgebraML;begin var value:=new Vector(Arr(1));"+std::string(callback)+";end.");
        abc::ExecutionOptions options;options.instruction_limit=1000;std::istringstream input;std::ostringstream output;
        if(cancelled)options.cancelled=[&]{return !output.str().empty();};
        error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="C","Vector callback resource checks must run after entering the user callback");
    }
    try{run("uses LinearAlgebraML;\nfunction Explode(x:real):real;\nbegin Result:=1 div Round(x-x);end;\nbegin var value:=new Vector(Arr(1));value.Apply(Explode);end.");check(false,"Expected Vector callback error");}
    catch(const abc::Error& failure){check(failure.code=="E_DIV_ZERO" && failure.location.line==3 && !failure.russian.empty(),"User Vector callbacks must preserve their own source location");}
    for(const auto call:{"value.Slice(-1,-1)","value.Slice(0,-1)","value.Slice(3,0)","value.Slice(1,2)","value.Head(-1)","value.Head(3)"})
        error([&]{run("uses LinearAlgebraML;begin var value:=new Vector(Arr(1,2));"+std::string(call)+";end.");},"E_ARGUMENT");
    error([]{run("uses LinearAlgebraML;begin var value:=new Vector(2);value.Slice(MaxInt,1);end.");},"E_BOUNDS");
    for(const auto call:{"missing.Slice(-1,0)","missing.Head(-1)","missing.ToIntArray"})
        error([&]{run("uses LinearAlgebraML;begin var missing:Vector;"+std::string(call)+";end.");},"E_NIL");
    error([]{run("uses LinearAlgebraML;begin var value:=new Vector(Arr(2.0,1.5));value.ToIntArray;end.");},"E_ARGUMENT");
    for(const auto number:{"2147483648.0","real.NaN","real.PositiveInfinity"})
        error([&]{run("uses LinearAlgebraML;begin var value:=new Vector(Arr("+std::string(number)+"));value.ToIntArray;end.");},"E_OVERFLOW");
    try{run("uses LinearAlgebraML;begin\nvar value:=new Vector(Arr(1.0,1.5));\nvar convert:()->array of integer:=value.ToIntArray;\nconvert();end.");check(false,"Expected saved Vector conversion failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==4 && !failure.russian.empty(),"Saved Vector methods must report the external invocation site");}
    try{run("uses LinearAlgebraML;begin\nvar value:=new Vector(1);Vector.DefaultStringFormat:='Q3';\nvar render:()->string:=value.ToString;\nWriteln(render());end.");check(false,"Expected saved Vector formatting failure");}
    catch(const abc::Error& failure){check(failure.code=="E_FORMAT" && failure.location.line==4 && !failure.russian.empty(),"Vector ToString must preserve the external formatting call site");}
    error([]{run("uses LinearAlgebraML;begin var missing:array of integer;var value:Vector:=missing;end.");},"E_ARGUMENT");
    error([]{run("uses LinearAlgebraML;begin var missing:array of real;Writeln(Vector(missing));end.");},"E_ARGUMENT");
    for(const auto source:{
        "uses LinearAlgebraML;begin var raw:array of byte;var v:Vector:=raw;end.",
        "uses LinearAlgebraML;begin var raw:array[,] of integer;var v:Vector:=raw;end.",
        "uses LinearAlgebraML;procedure Modify(var v:Vector);begin end;begin Modify(Arr(1));end.",
        "uses LinearAlgebraML;begin Writeln(Vector(1));end.",
        "uses LinearAlgebraML;begin Writeln(Vector());end.",
        "uses LinearAlgebraML;begin Writeln(Vector&<integer>(Arr(1)));end."})error([&]{(void)abc::compile(source);});
    for(const auto call:{"LabelsToInts(nil)","IntsToLabels(nil)","LabelsToInts(new Vector(Arr(0.5)))","LabelsToInts(new Vector(Arr(1.0+2e-12)))"})
        error([&]{run("uses MLUtilsABC,LinearAlgebraML;begin "+std::string(call)+";end.");},"E_ARGUMENT");
    for(const auto value:{"2147483648.0","real.NaN","real.PositiveInfinity"})
        error([&]{run("uses MLUtilsABC,LinearAlgebraML;begin LabelsToInts(new Vector(Arr("+std::string(value)+")));end.");},"E_OVERFLOW");
    for(const auto call:{"CheckSameLength(nil,nil)","CheckSameLength(new Vector(0),nil)"})
        error([&]{run("uses MLUtilsABC,LinearAlgebraML;begin "+std::string(call)+";end.");},"E_NIL");
    error([]{run("uses MLUtilsABC,LinearAlgebraML;begin CheckSameLength(new Vector(1),new Vector(2));end.");},"E_ML_DIMENSION");
    check(run("uses MLUtilsABC;begin Writeln(CloneOrNil(nil)=nil);end.")=="True\n","CloneOrNil must preserve nil without constructing a Vector");
    for(const auto source:{
        "uses MLUtilsABC;begin IntsToLabels(Arr(1.0));end.",
        "uses MLUtilsABC;begin LabelsToInts&<integer>(nil);end.",
        "uses MLUtilsABC;begin CheckSameLength(nil);end.",
        "uses MLUtilsABC;begin var f:integer->integer:=LabelsToInts;end.",
        "uses MLUtilsABC;begin var v:LinearAlgebraML.Vector;end."})error([&]{(void)abc::compile(source);});
    for(bool cancelled:{false,true}){
        const auto program=abc::compile("uses MLUtilsABC;begin var data:=new integer[100];Writeln(LabelsToInts(IntsToLabels(data)));end.");
        abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000 : 100;
        options.cancelled=[cancelled]{return cancelled;};std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");
    }
    for(const auto source:{
        "begin var v:Vector;end.",
        "uses LinearAlgebraML;begin var v:=new Vector();end.",
        "uses LinearAlgebraML;begin var v:=new Vector(1);v.Data:=Arr(1.0);end.",
        "uses LinearAlgebraML;begin var v:=new Vector(1);v.Length:=2;end.",
        "uses LinearAlgebraML;begin Vector.DefaultStringFormat();end.",
        "uses LinearAlgebraML;begin var v:=new Vector(1);var f:()->integer:=v.ToArray;end."})
        error([&]{(void)abc::compile(source);});
    error([]{run("uses LinearAlgebraML;begin var v:=new Vector(-1);end.");},"E_RANGE");
    for(const auto type:{"real","integer"})
        error([&]{run("uses LinearAlgebraML;begin var missing:array of "+std::string(type)+";var v:=new Vector(missing);end.");},"E_ARGUMENT");
    for(const auto statement:{"Writeln(v[-1])","v[1]:=7"})
        error([&]{run("uses LinearAlgebraML;begin var v:=new Vector(1);"+std::string(statement)+";end.");},"E_BOUNDS");
    error([]{run("uses LinearAlgebraML;begin var v:=new Vector(1);Vector.DefaultStringFormat:='Q3';Writeln(v);end.");},"E_FORMAT");
    for(bool cancelled:{false,true}){
        const auto program=abc::compile("uses LinearAlgebraML;begin var v:=new Vector(100);Writeln(v);end.");
        abc::ExecutionOptions options;options.instruction_limit=cancelled ? 10000 : 100;
        options.cancelled=[cancelled]{return cancelled;};std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");
    }
    {
        const auto program=abc::compile("uses LinearAlgebraML;begin var v:=new Vector(100);end.");
        abc::ExecutionOptions options;options.allocation_limit=10;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");
    }
    error([]{(void)abc::compile("begin var provided:boolean;ResolveRandomSeed(7,provided);end.");},"E_NAME");
    error([]{(void)abc::compile("uses MLUtilsABC;begin ResolveRandomSeed(7,False);end.");},"E_TYPE");
    error([]{(void)abc::compile("begin Writeln(Environment.TickCount);end.");},"E_NAME");
    error([]{(void)abc::compile("uses System;begin Environment.TickCount();end.");},"E_TYPE");
    error([]{(void)abc::compile("uses System;begin var callback:()->integer:=Environment.TickCount;end.");},"E_TYPE");
    error([]{(void)abc::compile("begin System.Environment.TickCount:=7;end.");});
    error([]{(void)abc::compile("uses MLUtilsABC;begin var classes:array of integer;EncodeLabels(Arr('aa'),classes);end.");},"E_TYPE");
    error([]{(void)abc::compile("uses MLUtilsABC;begin EncodeLabels(Arr('aa'),nil);end.");},"E_TYPE");
    for(const auto call:{"EncodeLabels(nil)","TransformLabelsInt(new integer[0],nil)","TransformLabels(nil,nil)"})
        error([&]{run(std::string("uses MLUtilsABC;begin ")+call+";end.");},"E_ARGUMENT");
    for(const auto call:{"TransformLabels(new string[0],nil)","DecodeLabels(nil,Arr('aa'))","DecodeLabels(Arr(-1),nil)","UniqueLabels(nil)"})
        error([&]{run(std::string("uses MLUtilsABC;begin ")+call+";end.");},"E_NIL");
    for(const auto call:{"TransformLabels(Arr('unknown'),Arr('aa'))","TransformLabelsInt(Arr(7),Arr(1))","DecodeLabels(Arr(-1),Arr('aa'))"})
        error([&]{run(std::string("uses MLUtilsABC;begin ")+call+";end.");},"E_ML");
    check(run("uses MLUtilsABC;begin Writeln(DecodeLabels(new integer[0],nil).Length);end.")=="0\n","Empty label decoding must not access nil classes");
    {
        const auto program=abc::compile("uses MLUtilsABC;begin var classes:array of string;EncodeLabels(Arr('aa'),classes);end.");
        abc::Instruction operation;bool found=false;for(const auto& routine:program.routines)for(const auto& instruction:routine.code)if(instruction.op==abc::Op::array_operation && (instruction.operand&255U)==static_cast<unsigned>(abc::ArrayOperation::ml_encode_labels_classes)){operation=instruction;found=true;}
        check(found,"ML label wrappers must expose a checked array operation");
        if(found){
            abc::Values values{program,1000};const auto array=operation.type,output=static_cast<abc::Type>(operation.operand>>8U);
            auto source=values.array(array,2);source->items[0]->value=std::u16string{u"aa"};source->items[1]->value=abc::NilString{};
            auto before=values.array(array,1);before->items[0]->value=std::u16string{u"keep"};auto classes=values.cell(array,before);
            const std::array<abc::Value,2> arguments{source,classes};abc::ExecutionOptions options;
            error([&]{abc::ml_label_invoke(values,array,output,abc::ArrayOperation::ml_encode_labels_classes,arguments,options);},"E_ARGUMENT");
            check(std::get<std::shared_ptr<abc::Aggregate>>(classes->value)==before,"Failed encoding must preserve the previous var classes array");
            source->items[1]->value=std::u16string{u"bb"};values.remaining=0;
            error([&]{abc::ml_label_invoke(values,array,output,abc::ArrayOperation::ml_encode_labels_classes,arguments,options);},"E_LIMIT");
            values.remaining=1000;options.instruction_limit=1;
            error([&]{abc::ml_label_invoke(values,array,output,abc::ArrayOperation::ml_encode_labels_classes,arguments,options);},"E_LIMIT");
            options=abc::ExecutionOptions{};options.cancelled=[] {return true;};
            error([&]{abc::ml_label_invoke(values,array,output,abc::ArrayOperation::ml_encode_labels_classes,arguments,options);},"E_CANCELLED");
        }
        for(unsigned change=0;change<2;++change){auto bad=program;for(auto& routine:bad.routines)for(auto& instruction:routine.code)if(instruction.op==abc::Op::array_operation && (instruction.operand&255U)==static_cast<unsigned>(abc::ArrayOperation::ml_encode_labels_classes)){
            if(change==0)instruction.operand=(instruction.operand&255U)|(static_cast<std::size_t>(abc::Type::boolean)<<8U);
            else instruction.operand=(instruction.operand&~std::size_t{255})|static_cast<unsigned>(abc::ArrayOperation::ml_transform_labels);
        }error([&]{abc::verify(bad);},"E_BYTECODE");}
    }
    {
        const auto program=abc::compile("uses SF;\nbegin SF.__InitModule__;\nwhile True do SF.__InitModule__;end.");abc::ExecutionOptions options;options.instruction_limit=200;
        std::istringstream input;std::ostringstream output;try{abc::execute(program,input,output,options);check(false,"Expected SF lifecycle loop instruction limit");}
        catch(const abc::Error& failure){check(failure.code=="E_LIMIT" && !failure.russian.empty() && failure.location.line==3,"Cached SF lifecycle methods must preserve external error sites");}
    }
    {
        const auto program=abc::compile("uses System.Collections.Generic;var data:array of integer;selector:integer->integer;function Source:array of integer;begin Write('S');Result:=data;end;function SelectorFactory:integer->integer;begin Write('F');Result:=selector;end;function ComparerFactory:IEqualityComparer<integer>;begin Write('C');Result:=nil;end;begin Source().GroupBy(SelectorFactory(),ComparerFactory());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");check(output.str()=="SFC","GroupBy must evaluate the comparer factory before nil argument checks");
    }
    {
        const auto program=abc::compile("uses System.Collections.Generic;type Policy=class(IEqualityComparer<integer>) public function GetHashCode(value:integer):integer;begin while True do begin end;end;function Equals(a,b:integer):boolean:=a=b;end;begin var groups:=Seq(1).GroupBy(x->x,new Policy);groups.GetEnumerator;end.");
        abc::ExecutionOptions options;options.instruction_limit=200;std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str().empty(),"GroupBy comparer callbacks must retain execution limits");
    }
    for(unsigned change=0;change<2;++change){
        auto program=abc::compile("begin var groups:=Seq(1).GroupBy(x->x,nil);end.");bool changed=false;
        for(auto& instruction:program.code)if(instruction.op==abc::Op::sequence_group){
            if(change==0)instruction.operand&=~abc::grouping_comparer_flag;
            else instruction.operand=(instruction.operand&~(std::size_t{32767}<<16U))|(static_cast<std::size_t>(abc::Type::integer)<<16U);
            changed=true;
        }
        check(changed,"Comparer grouping must retain a checked optional operand flag");error([&]{abc::verify(program);},"E_BYTECODE");
    }
    error([]{(void)abc::compile("uses System.Linq;type Selector=integer->integer;Groups=sequence of IGrouping<integer,integer>;begin var data:=Arr(1);var callback:Selector->Groups:=data.GroupBy;end.");},"E_TYPE");
    {
        const auto program=abc::compile("function Source:sequence of integer;begin Write('S');Result:=nil;end;function Selector:integer->integer;begin Write('F');Result:=x->x;end;begin Source().GroupBy(Selector());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");check(output.str()=="SF","GroupBy must evaluate both argument factories before nil validation");
    }
    for(unsigned mode=0;mode<3;++mode){
        const auto program=abc::compile("begin var query:=SeqGen(100000,x->x).GroupBy(x->x);query.GetEnumerator;end.");abc::ExecutionOptions options;
        if(mode==0)options.instruction_limit=200;
        if(mode==1)options.allocation_limit=64;
        unsigned polls=0;if(mode==2)options.cancelled=[&]{return ++polls>100;};
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output,options);},mode==2 ? "E_CANCELLED" : "E_LIMIT");check(output.str().empty(),"GroupBy must materialize under execution limits before yielding");
    }
    error([]{run("uses SF;begin var selector:integer->integer;Seq(1).GrBy(selector);end.");},"E_ARGUMENT");
    error([]{run("uses SF;begin var query:=Seq(1).GrBy(x->1 div (x-1));query.GetEnumerator;end.");},"E_DIV_ZERO");
    error([]{run("uses SF;begin var data:=new List<integer>;data.Add(1);var query:=data.GrBy(x->begin data.Add(2);Result:=x;end);query.GetEnumerator;end.");},"E_MODIFIED");
    error([]{run("uses SF;begin var cursor:=Seq(1).GrBy(x->x).GetEnumerator;cursor.Reset;end.");},"E_NOT_SUPPORTED");
    check(run("uses SF;begin var query:=Seq(1).GrBy(x->x);Writeln(query.GetType.Name);end.")=="GroupedEnumerable`3\n","GrBy must retain its closed runtime type metadata");
    error([]{(void)abc::compile("uses SF;begin var selector:integer->integer:=x->x;SF.GrBy(Seq(1),selector);end.");},"E_NAME");
    error([]{(void)abc::compile("uses SF;begin Seq(1).GrBy((x,i)->x);end.");},"E_TYPE");
    error([]{(void)abc::compile("uses SF;begin Seq(1).GrBy&<integer,string>(x->x);end.");},"E_TYPE");
    error([]{(void)abc::compile("uses SF;begin var entry:=Seq(1).GrBy(x->x).First;var cursor:=entry.GetEnumerator;end.");},"E_UNSUPPORTED");
    {
        const auto program=abc::compile("uses SF;function Source:sequence of integer;begin Write('S');Result:=nil;end;function Selector:integer->integer;begin Write('F');Result:=x->x;end;begin Source().GrBy(Selector());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");check(output.str()=="SF","GrBy must evaluate the selector factory before rejecting a nil source");
        const auto valid=run("uses SF;var trace:string;function Source:sequence of integer;begin trace+='S';Result:=Seq(1);end;function Selector:integer->integer;begin trace+='F';Result:=x->x;end;begin var query:=Source().GrBy(Selector());Writeln(trace);end.");check(valid=="SF\n","GrBy must capture source and selector once before enumeration");
    }
    for(unsigned mode=0;mode<3;++mode){
        const auto program=abc::compile("uses SF;begin var query:=SeqGen(100000,x->x).GrBy(x->x);query.GetEnumerator;end.");abc::ExecutionOptions options;
        if(mode==0)options.instruction_limit=200;
        if(mode==1)options.allocation_limit=64;
        unsigned polls=0;if(mode==2)options.cancelled=[&]{return ++polls>100;};
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output,options);},mode==2 ? "E_CANCELLED" : "E_LIMIT");check(output.str().empty(),"GrBy must buffer input under execution limits before yielding");
    }
    for(unsigned change=0;change<3;++change){auto program=abc::compile("uses SF;begin var query:=Seq(1).GrBy(x->x);end.");bool changed=false;
        for(auto& instruction:program.code)if(instruction.op==abc::Op::sequence_group){if(change==0)instruction.operand=0;if(change==1)instruction.operand=(instruction.operand&65535U)|(static_cast<std::size_t>(abc::Type::integer)<<16U);if(change==2)instruction.type=abc::Type::integer;changed=true;}
        check(changed,"GrBy must expose statically verified grouping metadata");error([&]{abc::verify(program);},"E_BYTECODE");
    }
    {
        const auto program=abc::compile("uses SF;\nbegin\n var first:=Seq(1).GrBy(x->x);\n var earlier:=first.First;\n var current:=Seq(2).GrBy(x->x).First;\n while True do begin\n  var key:=current.Key;\n end;\nend.");
        for(unsigned offset=0;offset<16;++offset){abc::ExecutionOptions options;options.instruction_limit=2000+offset;std::istringstream input;std::ostringstream output;
            try{abc::execute(program,input,output,options);check(false,"Expected grouping helper instruction limit");}
            catch(const abc::Error& failure){check(failure.code=="E_LIMIT" && !failure.russian.empty() && failure.location.line>=6,"Cached grouping helpers must retain the current external source site");}
        }
    }
    {
        const std::string prefix="uses SF;type ItemsView=IList<integer>;begin var items:=ItemsView(Arr(1,2,3).GrBy(x->0).First);";
        for(const auto operation:{"items.Add(7);","items.Remove(1);","items.Clear;","items.Insert(-1,7);","items.RemoveAt(-1);","items[0]:=7;","items[-1]:=7;"})
            error([&]{run(prefix+operation+"end.");},"E_NOT_SUPPORTED");
        error([&]{run(prefix+"Writeln(items[-1]);end.");},"E_RANGE");
        error([&]{run(prefix+"Writeln(items[3]);end.");},"E_RANGE");
        error([&]{run(prefix+"var missing:array of integer;items.CopyTo(missing,0);end.");},"E_ARGUMENT");
        error([&]{run(prefix+"items.CopyTo(new integer[2],0);end.");},"E_ARGUMENT");
        error([&]{run(prefix+"items.CopyTo(new integer[4],-1);end.");},"E_RANGE");
        error([&]{run(prefix+"items.CopyTo(new integer[4],5);end.");},"E_ARGUMENT");
        error([]{run("uses SF;type WrongView=IList<string>;begin var boxed:Object:=Arr(1).GrBy(x->0).First;var wrong:=WrongView(boxed);end.");},"E_CAST");
    }
    {
        const auto program=abc::compile("uses SF;type ItemsView=IList<integer>;function NextIndex:integer;begin Write('I');Result:=-1;end;function NextValue:integer;begin Write('V');Result:=8;end;begin var items:=ItemsView(Seq(1).GrBy(x->0).First);items[NextIndex()]:=NextValue();end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_NOT_SUPPORTED");check(output.str()=="IV","Readonly grouping setters must evaluate index and value before rejecting mutation");
    }
    {
        const auto program=abc::compile("uses SF;type Item=record(System.IEquatable<Item>) function Equals(other:Item):boolean;begin while True do begin end;end;end;ItemsView=IList<Item>;begin var items:=ItemsView(Arr(new Item).GrBy(x->0).First);items.Contains(new Item);end.");
        abc::ExecutionOptions options;options.instruction_limit=500;std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output,options);},"E_LIMIT");
    }
    for(const auto operation:{"IndexOf(new Item)","LastIndexOf(new Item)","Contains(new Item)"}){
        const auto program=abc::compile("type Item=record(System.IEquatable<Item>) function Equals(other:Item):boolean;begin while True do begin end;end;end;begin var data:=Arr(new Item);data."+std::string(operation)+";end.");
        abc::ExecutionOptions options;options.instruction_limit=300;std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output,options);},"E_LIMIT");
    }
    for(const auto operation:{"IndexOf()","LastIndexOf()","IndexOf(1,0,1)","LastIndexOf(1,0,1)","IndexOf('text')"})
        error([&]{(void)abc::compile("begin var data:=Arr(1);data."+std::string(operation)+";end.");},"E_TYPE");
    error([]{(void)abc::compile("begin Writeln(ER_EMPTY_DATASET);end.");},"E_NAME");
    error([]{(void)abc::compile("uses MLExceptions;begin ER_EMPTY_DATASET();end.");},"E_TYPE");
    error([]{(void)abc::compile("uses MLExceptions;begin MLExceptions.ER_EMPTY_DATASET();end.");},"E_TYPE");
    error([]{(void)abc::compile("uses MLExceptions;begin var count:integer:=ER_EMPTY_DATASET;end.");},"E_TYPE");
    error([]{(void)abc::compile("uses MLExceptions;begin ER_EMPTY_DATASET:='changed';end.");});
    error([]{(void)abc::compile("uses MLExceptions;begin MLExceptions.ER_EMPTY_DATASET:='changed';end.");});
    {
        std::ifstream reference(std::filesystem::path(abc::from_utf8(__FILE__)).parent_path()/"reference"/"matrix-pca-iterations-reference.out");
        check(bool(reference),"Original PCA adaptive-iteration reference must be present");
        std::string row;std::size_t count=0;
        while(std::getline(reference,row)){
            const auto separator=row.find('|');check(separator!=row.npos,"Malformed PCA iteration reference");if(separator==row.npos)continue;
            const auto columns=static_cast<std::int32_t>(std::stoi(row.substr(0,separator)));
            const auto expected=static_cast<std::int32_t>(std::stoi(row.substr(separator+1)));
            check(abc::matrix_pca_iteration_limit(columns)==expected,"PCA must retain source Int32 wrapping in its adaptive iteration limit");++count;
        }
        check(count==12,"PCA iteration reference must retain all original boundary cases");
    }
    const std::string pca_prefix="uses LinearAlgebraML;begin var nonfinite:=new Matrix(2,2);nonfinite[0,1]:=real.NaN;var empty:=new Matrix(0,0);var noRows:=new Matrix(0,2);var one:=new Matrix(1,2);var regular:=new Matrix(2,2);var zeroCols:=new Matrix(2,0);var huge:=new Matrix(2,1);huge[0,0]:=1e308;huge[1,0]:=-1e308;";
    for(const auto call:{"nonfinite.PCA(0)","empty.PCA(0)","empty.PCA(1)","noRows.PCA(1)","one.PCA(1)","regular.PCA(-1)","regular.PCA(3)","zeroCols.PCA(1)","huge.PCA(1)"})
        error([&]{run(pca_prefix+call+";end.");},"E_ARGUMENT");
    struct PcaFailure {const char* call;const char* english;const char* russian;};
    for(const auto& expected:std::initializer_list<PcaFailure>{
        {"regular.PCA(0)","k must be >= 1","k должно быть >= 1"},
        {"empty.PCA(1)","k cannot exceed number of features","k не может превышать число признаков"},
        {"noRows.PCA(1)","At least two samples required","Требуется как минимум два объекта"},
        {"nonfinite.PCA(0)","Matrix contains NaN or Infinity at [0,1]","Матрица содержит NaN или Infinity в позиции [0,1]"},
        {"huge.PCA(1)","Matrix contains NaN or Infinity at [0,0]","Матрица содержит NaN или Infinity в позиции [0,0]"}}){
        try{run(pca_prefix+expected.call+";end.");check(false,"Expected a source PCA error");}
        catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && std::string(failure.what())==expected.english && failure.russian==expected.russian,"PCA must preserve exact bilingual validation messages and covariance overflow order");}
    }
    error([]{run("uses LinearAlgebraML;begin var missing:Matrix;missing.PCA(1);end.");},"E_NIL");
    error([]{run("uses LinearAlgebraML;begin var missing:Matrix;var saved:integer->(Matrix,Vector):=missing.PCA;end.");},"E_ARGUMENT");
    for(const auto statement:{"value.PCA()","value.PCA(1,2)","value.PCA(1.5)","value.PCA('bad')","value.PCA(nil)","value.PCA(True)","var saved:()->(Matrix,Vector):=value.PCA","var saved:integer->(Vector,Matrix):=value.PCA"})
        error([&]{(void)abc::compile("uses LinearAlgebraML;begin var value:=new Matrix(2,2);"+std::string(statement)+";end.");},"E_TYPE");
    {
        const auto program=abc::compile("uses LinearAlgebraML;function NextK:integer;begin Write('K');Result:=0;end;begin var value:=new Matrix(2,2);value[0,1]:=real.NaN;value.PCA(NextK());end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(program,input,output);},"E_ARGUMENT");check(output.str()=="K","PCA must evaluate its argument before validating matrix entries");
    }
    try{run("uses LinearAlgebraML;\nbegin\nvar value:=new Matrix(2,2);var saved:integer->(Matrix,Vector):=value.PCA;\nsaved(0);\nend.");check(false,"Expected saved PCA argument failure");}
    catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==4 && !failure.russian.empty(),"Saved PCA must report its external invocation source site");}
    {
        const auto program=abc::compile("uses LinearAlgebraML;begin var value:=new Matrix(20,20);Write('R');value.PCA(1);end.");
        for(bool cancelled:{false,true}){
            abc::ExecutionOptions options;options.instruction_limit=cancelled ? 100000 : 500;
            std::istringstream input;std::ostringstream output;std::size_t polls=0;
            if(cancelled)options.cancelled=[&]{return output.str()=="R" && ++polls>=80;};
            error([&]{abc::execute(program,input,output,options);},cancelled ? "E_CANCELLED" : "E_LIMIT");check(output.str()=="R","PCA must retain instruction limits and cancellation inside its typed loops");
        }
        abc::ExecutionOptions options;options.allocation_limit=1000;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(program,input,output,options);},"E_LIMIT");check(output.str()=="R","PCA must account for independent centered and covariance allocations");
    }
    if(!failures)std::cout<<"SF import, shadowing, exact callable signatures and bilingual reader diagnostics checked\n";
    return failures ? 1 : 0;
}
