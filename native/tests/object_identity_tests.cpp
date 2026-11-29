#include "abc/core.hpp"
#include "../src/reflection.hpp"
#include "../src/record_value.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code,std::size_t line=0){
    try{action();check(false,"Expected Object identity error");}
    catch(const abc::Error& e){check(e.code==code && !e.russian.empty() && (!line || e.location.line==line),"Wrong Object error, language or location");}
}
void run(std::string_view source){auto p=abc::compile(source);std::istringstream in;std::ostringstream out;abc::execute(p,in,out);}
}
int main(){
    for(const auto source:{"begin\nvar value:Object:=nil;\nWriteln(value.GetHashCode);end.",
        "begin\nvar value:Object:=nil;\nvar method:Object->boolean:=value.Equals;end.",
        "begin\nvar value:Object:=nil;\nvar method:()->string:=value.ToString;end.",
        "begin\nvar value:Object:=nil;\nvar method:()->integer:=value.GetHashCode;end."})
        error([&]{run(source);},"E_NIL",3);
    const auto delayed=abc::compile("function Missing:Object;begin Write('R');Result:=nil;end;function Argument:Object;begin Write('A');Result:=1;end;begin\nWriteln(Missing().Equals(Argument()));end.");
    std::istringstream in;std::ostringstream out;error([&]{abc::execute(delayed,in,out);},"E_NIL",2);
    check(out.str()=="RA","Object.Equals must evaluate receiver and argument before nil failure");
    for(const auto source:{"begin var value:Object:=1;var wrong:integer->boolean:=value.Equals;end.",
        "begin var value:Object:=1;var wrong:()->int64:=value.GetHashCode;end.",
        "begin var value:Object:=1;Writeln(value.Equals());end.",
        "begin var value:Object:=1;Writeln(value.GetHashCode(1));end."})
        error([&]{abc::compile(source);},"E_TYPE");
    const auto original=abc::compile("begin var value:Object:=1;var method:()->integer:=value.GetHashCode;Writeln(method());end.");
    auto guard=original;bool changed=false;
    for(auto& instruction:guard.code)if(instruction.op==abc::Op::require_method_target){instruction.operand=0;changed=true;break;}
    check(changed,"Missing virtual Object receiver check");error([&]{abc::verify(guard);},"E_BYTECODE");
    auto damaged=abc::compile("begin var value:Object:=1;Writeln(value.GetHashCode);end.");changed=false;
    for(auto& instruction:damaged.code)if(instruction.op==abc::Op::reflection_call && instruction.operand==static_cast<std::size_t>(abc::ReflectionMethod::object_hash)){
        instruction.operand=static_cast<std::size_t>(abc::ReflectionMethod::object_equals);changed=true;break;
    }
    check(changed,"Missing typed Object hash call");error([&]{abc::verify(damaged);},"E_BYTECODE");
    for(const auto source:{
        "type P=class public function Equals(other:integer):boolean;override;begin Result:=True;end;end;begin end.",
        "type P=class public function Equals(var other:Object):boolean;override;begin Result:=True;end;end;begin end.",
        "type P=class public function GetHashCode:int64;override;begin Result:=1;end;end;begin end."})
        error([&]{abc::compile(source);},"E_TYPE");
    auto virtuals=abc::compile("type P=class public function Equals(other:Object):boolean;override;begin Result:=True;end;function GetHashCode:integer;override;begin Result:=17;end;end;begin var value:Object:=new P;Writeln(value.Equals(1),'|',value.GetHashCode);end.");
    bool equalsFlag=false,hashFlag=false;
    for(std::size_t n=0;n<virtuals.routines.size();++n){
        const auto& routine=virtuals.routines[n];
        if(!routine.object_equals_override && !routine.object_hash_override)continue;
        equalsFlag|=routine.object_equals_override;hashFlag|=routine.object_hash_override;
        auto invalid=virtuals;invalid.routines[n].virtual_root.reset();error([&]{abc::verify(invalid);},"E_BYTECODE");
        invalid=virtuals;invalid.routines[n].result=abc::Type::int64;error([&]{abc::verify(invalid);},"E_BYTECODE");
    }
    check(equalsFlag && hashFlag,"Missing typed Object virtual slots");
    for(const auto member:{"Equals(other:Object):boolean","GetHashCode:integer"}){
        const auto looping=abc::compile(std::string("type P=class public function ")+member+";override;begin while True do begin end;end;end;begin var value:Object:=new P;Writeln(value."+(std::string(member).starts_with("Equals") ? "Equals(1)" : "GetHashCode")+");end.");
        abc::ExecutionOptions options;options.instruction_limit=2000;
        std::istringstream source;std::ostringstream sink;
        error([&]{abc::execute(looping,source,sink,options);},"E_LIMIT");
        std::size_t checks=0;options.instruction_limit=1000000;options.cancelled=[&]{return ++checks>2;};
        error([&]{abc::execute(looping,source,sink,options);},"E_CANCELLED");
    }
    for(const auto source:{"begin Writeln(Object.Equals(1));end.","begin Writeln(Object.Equals(1,2,3));end.",
        "begin var wrong:(integer,Object)->boolean:=Object.Equals;end.",
        "begin var wrong:(Object,Object)->integer:=Object.Equals;end."})
        error([&]{abc::compile(source);},"E_TYPE");
    const auto shortcut=abc::compile("type P=class public function Equals(other:Object):boolean;override;begin while True do begin end;end;end;begin var value:Object:=new P;Writeln(Object.Equals(value,value),'|',Object.Equals(value,nil),'|',Object.Equals(nil,value));end.");
    std::istringstream shortcutIn;std::ostringstream shortcutOut;abc::ExecutionOptions shortcutOptions;shortcutOptions.instruction_limit=2000;
    abc::execute(shortcut,shortcutIn,shortcutOut,shortcutOptions);
    check(shortcutOut.str()=="True|False|False\n","Static Object.Equals must skip virtual callbacks for identical/nil references");
    const auto staticLoop=abc::compile("type P=class public function Equals(other:Object):boolean;override;begin while True do begin end;end;end;begin var value:Object:=new P;Writeln(Object.Equals(value,1));end.");
    error([&]{abc::execute(staticLoop,shortcutIn,shortcutOut,shortcutOptions);},"E_LIMIT");
    auto recordOverrides=abc::compile("type P=record n:integer;function Equals(other:Object):boolean;override;begin Result:=True;end;function GetHashCode:integer;override;begin Result:=n;end;end;begin var value:P;var boxed:Object:=value;Writeln(boxed.Equals(nil),'|',boxed.GetHashCode);end.");
    std::size_t recordSlots=0;
    for(std::size_t n=0;n<recordOverrides.routines.size();++n){
        const auto& method=recordOverrides.routines[n];if(!method.object_equals_override && !method.object_hash_override)continue;
        ++recordSlots;check(!method.virtual_root,"Record overrides must retain by-reference static record receivers");
        auto invalid=recordOverrides;invalid.routines[n].virtual_root=n;error([&]{abc::verify(invalid);},"E_BYTECODE");
        invalid=recordOverrides;invalid.routines[n].result=abc::Type::int64;error([&]{abc::verify(invalid);},"E_BYTECODE");
    }
    check(recordSlots==2,"Missing record Object overrides");
    for(const auto source:{"type P=record function Equals(other:integer):boolean;override;begin Result:=True;end;end;begin end.",
        "type P=record function GetHashCode:int64;override;begin Result:=1;end;end;begin end."})
        error([&]{abc::compile(source);},"E_TYPE");
    const auto recordLoop=abc::compile("type P=record function GetHashCode:integer;override;begin while True do begin end;end;end;begin var value:P;var boxed:Object:=value;Writeln(boxed.GetHashCode);end.");
    error([&]{abc::execute(recordLoop,shortcutIn,shortcutOut,shortcutOptions);},"E_LIMIT");
    error([&]{abc::compile("type P=record function GetHashCode:integer;override;begin Result:=inherited GetHashCode;end;end;begin end.");},"E_UNSUPPORTED");
    error([&]{abc::compile("type P=record n:^integer;function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;begin end.");},"E_UNSUPPORTED");
    auto baseEquals=abc::compile("type P=record n:integer;function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;begin var value:P;Writeln(value.Equals(value));end.");
    auto cyclic=baseEquals;abc::Type cycleOwner=abc::Type::invalid;
    for(const auto& method:cyclic.routines)if(method.object_equals_override)cycleOwner=method.owner;
    check(cycleOwner!=abc::Type::invalid,"Missing record cycle target");
    if(cycleOwner!=abc::Type::invalid){
        auto& shape=cyclic.types[static_cast<unsigned>(cycleOwner)-64U];shape.fields[0].type=cycleOwner;
        check(!abc::supported_record_base_fields(cyclic.types,shape),"By-value record cycles must be rejected before execution");
        error([&]{abc::verify(cyclic);},"E_BYTECODE");
    }
    changed=false;
    for(auto& method:baseEquals.routines)for(auto& instruction:method.code)
        if(instruction.op==abc::Op::reflection_call && instruction.operand==static_cast<std::size_t>(abc::ReflectionMethod::class_default_equals)){
            instruction.operand=static_cast<std::size_t>(abc::ReflectionMethod::class_default_hash);changed=true;
        }
    check(changed,"Missing typed record base equality");error([&]{abc::verify(baseEquals);},"E_BYTECODE");
    const auto fieldLoop=abc::compile("type C=class public function Equals(other:Object):boolean;override;begin while True do begin end;end;end;R=record value:C;function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;begin var a:R;a.value:=new C;var b:R;Writeln(a.Equals(b));end.");
    error([&]{abc::execute(fieldLoop,shortcutIn,shortcutOut,shortcutOptions);},"E_LIMIT");
    std::size_t fieldPolls=0;shortcutOptions.cancelled=[&]{return ++fieldPolls>2;};
    error([&]{abc::execute(fieldLoop,shortcutIn,shortcutOut,shortcutOptions);},"E_CANCELLED");
    const auto recordText=abc::compile("type P=record function ToString:string;override;begin Result:='text';end;end;begin var value:P;var boxed:Object:=value;Writeln(boxed.ToString);end.");
    std::size_t textSlots=0;
    for(std::size_t n=0;n<recordText.routines.size();++n){
        if(!recordText.routines[n].object_to_string_override)continue;
        ++textSlots;check(!recordText.routines[n].virtual_root,"Record ToString must use its by-reference record receiver");
        auto invalid=recordText;invalid.routines[n].virtual_root=n;error([&]{abc::verify(invalid);},"E_BYTECODE");
        invalid=recordText;invalid.routines[n].result=abc::Type::integer;error([&]{abc::verify(invalid);},"E_BYTECODE");
        invalid=recordText;invalid.routines[n].constructor=true;error([&]{abc::verify(invalid);},"E_BYTECODE");
        invalid=recordText;invalid.routines[n].parameters[0].by_reference=false;error([&]{abc::verify(invalid);},"E_BYTECODE");
        invalid=recordText;invalid.routines[n].captures.push_back(0);error([&]{abc::verify(invalid);},"E_BYTECODE");
    }
    check(textSlots==1,"Missing record ToString override metadata");
    for(const auto source:{"type P=record function ToString:integer;override;begin Result:=1;end;end;begin end.",
        "type P=record function ToString(value:integer):string;override;begin Result:='';end;end;begin end.",
        "type P=record function ToString:string;virtual;begin Result:='';end;end;begin end.",
        "type P=record function ToString:string;override;begin Result:='';end;end;begin var value:P;var wrong:()->integer:=value.ToString;end."})
        error([&]{abc::compile(source);},"E_TYPE");
    for(const auto call:{"boxed.ToString","Format('{0}',boxed)","FormatSafe('{0}',new Object[1](boxed))","value.ToString","saved()"}){
        const auto looping=abc::compile(std::string("type P=record function ToString:string;override;begin while True do begin end;end;end;begin var value:P;var boxed:Object:=value;var saved:()->string:=value.ToString;Writeln(")+call+");end.");
        abc::ExecutionOptions options;options.instruction_limit=2000;
        std::istringstream source;std::ostringstream sink;
        error([&]{abc::execute(looping,source,sink,options);},"E_LIMIT");
        std::size_t polls=0;options.instruction_limit=1000000;options.cancelled=[&]{return ++polls>2;};
        error([&]{abc::execute(looping,source,sink,options);},"E_CANCELLED");
    }
    error([&]{run("type P=record function ToString:string;override;begin var zero:=0;Result:=(1 div zero).ToString;end;end;begin var value:P;var boxed:Object:=value;Writeln(boxed.ToString);end.");},"E_DIV_ZERO");
    auto pointerText=abc::compile("type R=record data:^integer;function ToString:string;override;begin Result:='pointer';end;end;begin var value:R;Writeln(value);end.");
    bool textFlag=false;
    for(auto& method:pointerText.routines)if(method.object_to_string_override){method.object_to_string_override=false;textFlag=true;}
    check(textFlag,"Missing record text override used by output verification");
    error([&]{abc::verify(pointerText);},"E_BYTECODE");
    for(const auto source:{
        "type R=record n:integer;end;begin var value:R;Writeln(value.ToString(1));end.",
        "type R=record n:integer;end;begin var value:R;var wrong:()->integer:=value.ToString;end.",
        "type C=class end;begin var value:=new C;var wrong:integer->string:=value.ToString;end."})
        error([&]{abc::compile(source);},"E_TYPE");
    error([&]{run("type C=class end;begin var value:C;var saved:()->string:=value.ToString;end.");},"E_NIL");
    for(const auto call:{"Writeln(value)","Writeln(Arr(value))","Arr(value).Print"}){
        const auto looping=abc::compile(std::string("type R=record data:^integer;function ToString:string;override;begin while True do begin end;end;end;begin var value:R;")+call+";end.");
        abc::ExecutionOptions options;options.instruction_limit=2000;
        std::istringstream source;std::ostringstream sink;
        error([&]{abc::execute(looping,source,sink,options);},"E_LIMIT");
        std::size_t polls=0;options.instruction_limit=1000000;options.cancelled=[&]{return ++polls>2;};
        error([&]{abc::execute(looping,source,sink,options);},"E_CANCELLED");
    }
    if(!failures)std::cout<<"Class/record Object identity and text, virtual slots, copy policies, limits and verification checked\n";
    return failures ? 1 : 0;
}
