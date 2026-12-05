#include "abc/core.hpp"
#include "../src/reflection.hpp"
#include "../src/optional_attribute.hpp"
#include "../src/countries.hpp"
#include "../src/grouping.hpp"
#include "../src/type_names.hpp"
#include <iostream>
#include <sstream>

namespace {
int failures=0;
void require(bool condition,std::string_view message) {
    if(!condition){++failures;std::cerr<<message<<'\n';}
}
template<class Action> void expect_error(Action action,std::string_view code) {
    try{action();require(false,std::string("Expected ")+std::string(code));}
    catch(const abc::Error& error){
        require(error.code==code,std::string("Expected ")+std::string(code)+", got "+error.code);
        require(!error.russian.empty(),"Diagnostic has no Russian text");
    }
}
void execute(std::string_view source) {
    const auto program=abc::compile(source);
    std::istringstream input;
    std::ostringstream output;
    abc::execute(program,input,output);
}
}

int main() {
    {
        const auto program=abc::compile("uses SF;begin var groups:=Arr('aa').GrBy(x->x.Length);end.");
        abc::Type owner=abc::Type::invalid,group=abc::Type::invalid,query=abc::Type::invalid,inner=abc::Type::invalid,outer=abc::Type::invalid,array=abc::Type::invalid;
        for(std::size_t n=0;n<program.types.size();++n){const auto& type=program.types[n];if(type.name==abc::grouping_class_name)owner=static_cast<abc::Type>(64+n);if(abc::grouping_interface_type(type))group=static_cast<abc::Type>(64+n);}
        for(std::size_t n=0;n<program.types.size();++n){const auto& type=program.types[n];const auto id=static_cast<abc::Type>(64+n);if(type.kind==abc::CompoundKind::sequence && type.element==group)query=id;if(type.kind==abc::CompoundKind::enumerator && type.element==group)outer=id;if(type.kind==abc::CompoundKind::enumerator && type.element==abc::Type::string)inner=id;if(type.kind==abc::CompoundKind::array && type.element==group)array=id;}
        require(owner!=abc::Type::invalid && group!=abc::Type::invalid && query!=abc::Type::invalid && inner!=abc::Type::invalid && outer!=abc::Type::invalid && array!=abc::Type::invalid,"Grouping metadata must retain all closed type dependencies");
        const auto query_impl=32U+static_cast<unsigned>(abc::SequenceProvider::grouping)*16U,cursor_impl=32U+static_cast<unsigned>(abc::SequenceProvider::grouped_values)*16U;
        for(const auto descriptor:{abc::ReflectedType{owner},abc::ReflectedType{query,query_impl,owner},abc::ReflectedType{outer,cursor_impl,array},abc::ReflectedType{inner,cursor_impl+1,owner}}){
            require(abc::reflected_type_valid(program,descriptor),"Closed grouping runtime descriptor must be valid");auto bad=descriptor;bad.source=abc::Type::integer;require(!abc::reflected_type_valid(program,bad),"Grouping descriptor must reject the wrong source type");
            if(descriptor.implementation){bad=descriptor;bad.implementation+=2;require(!abc::reflected_type_valid(program,bad),"Grouping descriptor must reject unknown variants");}
        }
        auto bad=program;bool changed=false;for(auto& routine:bad.routines)for(auto& instruction:routine.code)if(instruction.op==abc::Op::grouped_values){instruction.operand=(instruction.operand&65535U)|(static_cast<std::size_t>(abc::Type::real)<<16U);changed=true;}
        require(changed,"Grouping element enumerators must retain a verified closed owner");expect_error([&]{abc::verify(bad);},"E_BYTECODE");
        auto legacy=program;for(auto& routine:legacy.routines)for(auto& instruction:routine.code)if(instruction.op==abc::Op::grouped_values)instruction.operand&=65535U;abc::verify(legacy);
    }
    for(const auto source:{"type G=IGrouping<integer,string>;begin end.","uses SF;type G=IGrouping<integer,string>;begin end."})
        expect_error([&]{(void)abc::compile(source);},"E_NAME");
    expect_error([]{(void)abc::compile("uses System.Linq;type G=IGrouping<integer,string>;begin var value:G;value.Key:=1;end.");},"E_TYPE");
    expect_error([]{execute("type G=System.Linq.IGrouping<integer,string>;begin var value:G;Writeln(value.Key);end.");},"E_NIL");
    expect_error([]{execute("type G=System.Linq.IGrouping<integer,string>;begin typeof(G).GetProperty('Key').GetValue(nil);end.");},"E_TARGET");
    expect_error([]{execute("type G=System.Linq.IGrouping<integer,string>;begin typeof(G).GetProperty('Key').SetValue(nil,1);end.");},"E_ARGUMENT");
    expect_error([]{execute("begin var kind:System.Type;kind.GetGenericArguments;end.");},"E_NIL");
    expect_error([]{execute("begin var kind:System.Type;Writeln(kind.IsGenericType);end.");},"E_NIL");
    expect_error([]{execute("begin var kind:System.Type;Writeln(kind.BaseType);end.");},"E_NIL");
    expect_error([]{(void)abc::compile("uses SF;begin var groups:=Arr(1).GrBy(x->x);groups.GetType.BaseType();end.");},"E_TYPE");
    {
        const auto program=abc::compile("type G=System.Linq.IGrouping<integer,string>;begin end.");
        for(std::size_t n=0;n<program.types.size();++n)if(abc::grouping_interface_type(program.types[n])){
            for(unsigned change=0;change<3;++change){auto bad=program;auto& data=bad.types[n].interfaces.edit();
                if(change==0)data.parents.clear();
                if(change==1)data.members[0].kind=abc::InterfaceMemberKind::set;
                if(change==2)data.members[1].result=abc::Type::integer;
                expect_error([&]{abc::verify(bad);},"E_BYTECODE");
            }
        }
    }
    for(const auto declaration:{"var callback:integer->():=value.AddFirst;","var callback:()->():=value.RemoveFirst;",
        "var callback:()->():=value.Print;"})
        expect_error([&]{execute(std::string("uses Collections;begin var value:LinkedList<integer>;")+declaration+"end.");},"E_ARGUMENT");
    expect_error([]{execute("uses Collections;begin var value:LinkedList<integer>;var callback:()->string:=value.ToString;end.");},"E_NIL");
    expect_error([]{execute("uses Collections;begin var value:AssocArray<integer,string>;var callback:()->():=value.Print;end.");},"E_ARGUMENT");
    expect_error([]{execute("uses Collections;begin var value:AssocArray<integer,string>;var callback:()->string:=value.ToString;end.");},"E_NIL");
    for(const auto source:{
        "uses Collections;begin var value:LinkedList<integer>;var callback:string->():=value.AddFirst;end.",
        "uses Collections;begin var value:LinkedList<integer>;var callback:()->LinkedListNode<integer>:=value.First;end.",
        "uses Collections;begin var value:AssocArray<integer,string>;var callback:()->integer:=value.ToString;end."})
        expect_error([&]{(void)abc::compile(source);},"E_TYPE");
    for(const auto collection:{"DynArray","SimpleSet"}){
        const auto prefix=std::string("uses Collections;begin var value:")+collection+"<integer>;";
        expect_error([&]{execute(prefix+"var callback:integer->():=value.Add;end.");},"E_ARGUMENT");
        expect_error([&]{execute(prefix+"var callback:()->string:=value.ToString;end.");},"E_NIL");
        expect_error([&]{(void)abc::compile(prefix+"var callback:string->():=value.Add;end.");},"E_TYPE");
    }
    for(const auto property:{"Count","Capacity"})
        expect_error([&]{(void)abc::compile(std::string("uses Collections;begin var value:DynArray<integer>;var callback:()->integer:=value.")+property+";end.");},"E_TYPE");
    for(const auto collection:{"Stack","Queue"}){
        const auto prefix=std::string("uses Collections;begin var value:")+collection+"<integer>;";
        const auto add=std::string_view(collection)=="Stack" ? "Push" : "Enqueue";
        const auto remove=std::string_view(collection)=="Stack" ? "Pop" : "Dequeue";
        for(const auto declaration:{std::string("var callback:integer->():=value.")+add+";",
            std::string("var callback:()->integer:=value.")+remove+";",
            std::string("var callback:()->integer:=value.Top;"),std::string("var callback:()->boolean:=value.IsEmpty;"),
            std::string("var callback:()->():=value.Print;"),std::string("var callback:()->():=value.Println;")})
            expect_error([&]{execute(prefix+declaration+"end.");},"E_ARGUMENT");
        expect_error([&]{execute(prefix+"var callback:()->string:=value.ToString;end.");},"E_NIL");
        expect_error([&]{(void)abc::compile(prefix+"var callback:string->():=value."+add+";end.");},"E_TYPE");
    }
    for(const auto declaration:{
        "var callback:integer->():=value.Add;","var callback:=value.Add;",
        "var callback:integer->boolean:=value.Contains;","var callback:integer->():=value.RemoveAt;",
        "var callback:()->():=value.Clear;"})
        expect_error([&]{execute(std::string("begin var value:List<integer>;")+declaration+"end.");},"E_ARGUMENT");
    for(const auto declaration:{
        "var callback:int64->():=value.Add;","var callback:integer->integer:=value.Contains;",
        "var callback:()->integer:=value.Clear;"})
        expect_error([&]{(void)abc::compile(std::string("begin var value:List<integer>;")+declaration+"end.");},"E_TYPE");
    auto list_method_program=abc::compile("begin var values:=new List<integer>;var appendValue:integer->():=values.Add;appendValue(7);end.");
    auto invalid_list_capture=list_method_program;
    for(auto& instruction:invalid_list_capture.code)if(instruction.op==abc::Op::require_method_target)instruction.operand=1;
    expect_error([&]{abc::verify(invalid_list_capture);},"E_BYTECODE");
    for(const auto declaration:{"var callback:(Object)->boolean:=value.Equals;","var callback:=value.Equals;","var callback:()->integer:=value.GetHashCode;"})
        expect_error([&]{execute(std::string("uses Countries;begin var value:Country;")+declaration+"end.");},"E_NIL");
    for(const auto parameter:{"Country","string","integer"})
        expect_error([&]{(void)abc::compile(std::string("uses Countries;begin var value:Country;var callback:(")+parameter+")->boolean:=value.Equals;end.");},"E_TYPE");
    expect_error([]{(void)abc::compile("uses Countries;begin var value:Country;var callback:()->int64:=value.GetHashCode;end.");},"E_TYPE");
    auto method_value_program=abc::compile("uses Countries;begin var value:=new Country('A','B',1,'C');var callback:(Object)->boolean:=value.Equals;Writeln(callback(value));end.");
    auto invalid_country_method=method_value_program;
    for(auto& routine:invalid_country_method.routines)if(routine.name.find(".$method_")!=std::string::npos)routine.virtual_root.reset();
    expect_error([&]{abc::verify(invalid_country_method);},"E_BYTECODE");
    for(const auto source:{
        "uses Countries;begin var value:=new Country;end.",
        "uses Countries;type Derived=class(Country)end;begin var value:=new Derived('A');end.",
        "uses Countries;type Derived=class(Country)constructor Create;begin inherited Create('A');end;end;begin end.",
        "uses Countries;type Derived=class(Country)constructor Create;begin inherited Create('A','B','wrong','C');end;end;begin end."})
        expect_error([&]{(void)abc::compile(source);},"E_TYPE");
    auto native_constructor=abc::compile("uses Countries;type Derived=class(Country)end;begin var value:=new Derived('A','B',1,'C');Writeln(value.Название);end.");
    auto invalid_country_constructor=native_constructor;
    for(auto& routine:invalid_country_constructor.routines)if(routine.name.ends_with(".$constructor"))routine.parameters[3].type=abc::Type::real;
    expect_error([&]{abc::verify(invalid_country_constructor);},"E_BYTECODE");
    for(const auto call:{"Equals(nil)","GetHashCode","GetHashCode()"})
        expect_error([&]{execute(std::string("uses Countries;begin var value:Country;Writeln(value.")+call+");end.");},"E_NIL");
    for(const auto call:{"Equals()","Equals(1,2)","GetHashCode(1)"})
        expect_error([&]{(void)abc::compile(std::string("uses Countries;begin var value:Country;Writeln(value.")+call+");end.");},"E_TYPE");
    auto country_hash=abc::compile("uses Countries;begin var value:=new Country('A','B',1,'C');Writeln(value.GetHashCode);end.");
    auto forged_country_call=country_hash;
    for(auto& instruction:forged_country_call.code)if(instruction.op==abc::Op::countries_call
        && instruction.operand==static_cast<std::size_t>(abc::CountriesMethod::get_hash_code))
        instruction.operand=static_cast<std::size_t>(abc::CountriesMethod::equals);
    expect_error([&]{abc::verify(forged_country_call);},"E_BYTECODE");
    for(const auto member:{"MemberType","Attributes","IsSpecialName"}){
        expect_error([&]{execute(std::string("uses System.Reflection;begin var p:PropertyInfo;Writeln(p.")+member+");end.");},"E_NIL");
        expect_error([&]{(void)abc::compile(std::string("uses System.Reflection;begin var p:PropertyInfo;Writeln(p.")+member+"());end.");},"E_TYPE");
    }
    expect_error([]{execute("uses System.Reflection;begin var member:MemberInfo;Writeln(member.MemberType);end.");},"E_NIL");
    for(const auto source:{
        "uses System.Reflection;begin var p:PropertyInfo;p.Attributes:=PropertyAttributes.None;end.",
        "uses System.Reflection;begin var member:MemberInfo;Writeln(member.Attributes);end."})
        expect_error([&]{(void)abc::compile(source);},"E_TYPE");
    auto property_flag_metadata=abc::compile("uses System.Reflection;begin Writeln(MemberTypes.Property,'|',PropertyAttributes.None);end.");
    for(const auto name:{abc::member_types_type_name,abc::property_attributes_type_name}){
        auto forged=property_flag_metadata;
        for(auto& type:forged.types)if(type.name==name)type.enum_members.back().value^=1;
        expect_error([&]{abc::verify(forged);},"E_BYTECODE");
    }
    for(const auto type:{"MemberTypes","PropertyAttributes"})
        for(const auto input:{"byte(16)","Other.Many"})
            expect_error([&]{(void)abc::compile(std::string("uses System.Reflection;type Other=(Many=16);begin var inputValue:=")+input+";Writeln("+type+"(inputValue));end.");},"E_TYPE");
    for(const auto call:{"GetCustomAttributes(False)","GetCustomAttributes(typeof(integer),False)","IsDefined(typeof(integer),False)"})
        expect_error([&]{execute(std::string("uses System.Reflection;begin var p:ParameterInfo;Writeln(p.")+call+");end.");},"E_NIL");
    for(const auto call:{"GetCustomAttributes(nil,False)","IsDefined(nil,False)"})
        expect_error([&]{execute(std::string("type C=class public function Get(n:integer:=7):integer:=n;property Item[n:integer]:integer read Get;end;begin var p:=typeof(C).GetProperty('Item').GetIndexParameters[0];p.")+call+";end.");},"E_ARGUMENT");
    for(const auto call:{"GetHashCode","Equals(nil)","Match(nil)","IsDefaultAttribute","TypeId"})
        expect_error([&]{execute(std::string("uses System.Runtime.InteropServices;begin var a:OptionalAttribute;Writeln(a.")+call+");end.");},"E_NIL");
    for(const auto source:{
        "uses System.Runtime.InteropServices;type Child=class(OptionalAttribute)end;begin end.",
        "uses System.Runtime.InteropServices;begin var a:=new OptionalAttribute(1);end."})
        expect_error([&]{(void)abc::compile(source);},"E_TYPE");
    auto optional_metadata=abc::compile("uses System.Runtime.InteropServices;begin var a:=new OptionalAttribute;Writeln(a.GetType.FullName);end.");
    auto bad_optional=optional_metadata;
    for(auto& type:bad_optional.types)if(type.name==abc::optional_attribute_name)type.key=abc::Type::invalid;
    expect_error([&]{abc::verify(bad_optional);},"E_BYTECODE");
    for(const auto member:{"IsIn","IsOut","IsRetval","Attributes","IsOptional","HasDefaultValue","DefaultValue","RawDefaultValue"}){
        expect_error([&]{execute(std::string("uses System.Reflection;begin var p:ParameterInfo;Writeln(p.")+member+");end.");},"E_NIL");
        expect_error([&]{(void)abc::compile(std::string("uses System.Reflection;begin var p:ParameterInfo;Writeln(p.")+member+"());end.");},"E_TYPE");
    }
    auto flag_metadata=abc::compile("uses System.Reflection;begin Writeln(ParameterAttributes.Optional);end.");
    for(const auto input:{"byte(16)","shortint(16)","smallint(16)","word(16)","longword(16)","int64(16)","uint64(16)","single(16)","real(16)","char(16)","true","Other.Many"})
        expect_error([&]{(void)abc::compile(std::string("uses System.Reflection;type Other=(One=1,Many=4112);begin var inputValue:=")+input+";Writeln(ParameterAttributes(inputValue));end.");},"E_TYPE");
    for(const auto input:{"byte(16)","int64(16)","'bad'","true"})
        expect_error([&]{execute(std::string("uses System.Reflection;begin var boxed:Object:=")+input+";Writeln(ParameterAttributes(boxed));end.");},"E_CAST");
    expect_error([]{execute("uses System.Reflection;begin var boxed:Object;Writeln(ParameterAttributes(boxed));end.");},"E_NIL");
    for(const auto operation:{"Low","High"})
        expect_error([&]{(void)abc::compile(std::string("uses System.Reflection;begin var flags:=ParameterAttributes.Optional;Writeln(")+operation+"(flags));end.");},"E_TYPE");
    expect_error([]{(void)abc::compile("type Alias=System.Reflection.ParameterAttributes;begin Writeln(High(Alias));end.");},"E_TYPE");
    auto forged_bounds=abc::compile("uses System.Reflection;begin var flags:=ParameterAttributes.Optional;Writeln(Succ(flags));end.");
    for(auto& instruction:forged_bounds.code)if(instruction.op==abc::Op::enum_call
        && instruction.operand==static_cast<std::size_t>(abc::EnumMethod::successor))instruction.operand=static_cast<std::size_t>(abc::EnumMethod::high_value);
    expect_error([&]{abc::verify(forged_bounds);},"E_BYTECODE");
    for(unsigned change=0;change<4;++change){
        auto forged=flag_metadata;
        for(auto& type:forged.types)if(type.name==abc::parameter_attributes_type_name){
            if(change==0)type.enum_members[5].value=17;
            if(change==1)type.enum_flags=false;
            if(change==2)type.enum_members[0].text="Zero";
            if(change==3)type.display_name="Wrong";
        }
        expect_error([&]{abc::verify(forged);},"E_BYTECODE");
    }
    auto default_metadata=abc::compile("type C=class public function GetValue(IndexValue:integer:=7):integer:=IndexValue;property Item[n:integer]:integer read GetValue;end;begin Writeln(typeof(C).GetProperty('Item').GetIndexParameters[0].DefaultValue);end.");
    for(unsigned change=0;change<5;++change){
        auto forged=default_metadata;
        for(auto& routine:forged.routines)for(auto& parameter:routine.parameters)if(parameter.reflected_default){
            if(change==0)parameter.reflected_default=std::make_shared<const abc::Value>(std::u16string(u"wrong"));
            if(change==1)parameter.reflected_default=std::make_shared<const abc::Value>(abc::NilString{});
            if(change==2)parameter.read_only=true;
            if(change==3)parameter.reflected_default=std::make_shared<const abc::Value>(std::shared_ptr<abc::Aggregate>{});
            if(change==4){routine.parameters.front().reflected_default=std::make_shared<const abc::Value>(abc::NilString{});}
        }
        expect_error([&]{abc::verify(forged);},"E_BYTECODE");
    }
    for(const auto suffix:{
        "var filters:array of System.Type;typeof(C).GetProperty('Value',filters);",
        "var filters:=new System.Type[1];typeof(C).GetProperty('Value',filters);",
        "typeof(C).GetProperty('Value',typeof(integer),nil);",
        "var filters:array of System.Type;typeof(C).GetProperty('Value',typeof(integer),filters);"})
        expect_error([&]{execute(std::string("type C=class public property Value:integer read 1;end;begin ")+suffix+"end.");},"E_ARGUMENT");
    expect_error([]{(void)abc::compile("type C=class public property Value:integer read 1;end;begin typeof(C).GetProperty('Value',nil,nil);end.");},"E_TYPE");
    expect_error([]{execute("type C=class public property Value:integer read 1;end;begin var filter:System.Type;typeof(C).GetProperty('Value',filter);end.");},"E_ARGUMENT");
    expect_error([]{execute("type C=class public property Value:integer read 1;end;begin typeof(C).GetProperty(nil,typeof(integer));end.");},"E_ARGUMENT");
    for(const auto filter:{"nil","1","True"})
        expect_error([&]{(void)abc::compile(std::string("type C=class public property Value:integer read 1;end;begin typeof(C).GetProperty('Value',")+filter+");end.");},"E_TYPE");
    for(const auto member:{"Name","DeclaringType","ReflectedType","ToString","GetCustomAttributes(False)","IsDefined(typeof(Attribute),False)"})
        expect_error([&]{execute(std::string("uses System,System.Reflection;begin var m:MemberInfo;Writeln(m.")+member+");end.");},"E_NIL");
    expect_error([]{execute("uses System.Reflection;begin var p:ParameterInfo;Writeln(p.Member);end.");},"E_NIL");
    for(const auto source:{
        "uses System.Reflection;begin var m:=new MemberInfo;end.",
        "uses System.Reflection;begin var m:MemberInfo;Writeln(m.CanRead);end.",
        "uses System.Reflection;begin var p:ParameterInfo;Writeln(p.Member());end."})
        expect_error([&]{(void)abc::compile(source);},"E_TYPE");
    for(const auto type:{"MemberInfo","PropertyInfo","ParameterInfo"})
        expect_error([&]{(void)abc::compile(std::string("uses System.Reflection;type Custom=class(")+type+")end;begin end.");},"E_UNSUPPORTED");
    for(const auto member:{"Name","Position","ParameterType","ToString"})
        expect_error([&]{execute(std::string("uses System.Reflection;begin var parameter:ParameterInfo;Writeln(parameter.")+member+");end.");},"E_NIL");
    for(const auto source:{
        "uses System.Reflection;begin var parameter:=new ParameterInfo;end.",
        "uses System.Reflection;begin var parameter:ParameterInfo;Writeln(parameter.Name());end.",
        "uses System.Reflection;begin var parameter:ParameterInfo;parameter.Position:=1;end."})
        expect_error([&]{(void)abc::compile(source);},"E_TYPE");
    auto parameter_program=abc::compile("type C=class public function Get(IndexValue:integer):integer:=IndexValue;property Item[position:integer]:integer read Get;end;begin Writeln(typeof(C).GetProperty('Item').GetIndexParameters[0].Name);end.");
    auto invalid_parameter_shape=parameter_program;
    for(auto& type:invalid_parameter_shape.types)if(type.name==abc::parameter_info_class_name)type.fields[2].type=abc::Type::real;
    expect_error([&]{abc::verify(invalid_parameter_shape);},"E_BYTECODE");
    auto invalid_member_shape=parameter_program;
    for(auto& type:invalid_member_shape.types)if(type.name==abc::member_info_class_name)type.abstract_class=false;
    expect_error([&]{abc::verify(invalid_member_shape);},"E_BYTECODE");
    auto missing_member_base=parameter_program;
    for(auto& type:missing_member_base.types)if(type.name==abc::property_info_class_name)type.key=abc::Type::invalid;
    expect_error([&]{abc::verify(missing_member_base);},"E_BYTECODE");
    auto forged_member_subclass=parameter_program;
    for(std::size_t index=0;index<forged_member_subclass.types.size();++index)
        if(forged_member_subclass.types[index].name==abc::member_info_class_name){
            auto subclass=forged_member_subclass.types[index];subclass.name="$forged";subclass.abstract_class=false;
            subclass.key=static_cast<abc::Type>(64+index);forged_member_subclass.types.push_back(std::move(subclass));break;
        }
    expect_error([&]{abc::verify(forged_member_subclass);},"E_BYTECODE");
    auto exposed_parameter=parameter_program;
    for(auto& instruction:exposed_parameter.code)if(instruction.op==abc::Op::reflection_call
        && exposed_parameter.types[static_cast<unsigned>(instruction.type)-64U].name==abc::parameter_info_class_name){
        instruction.op=abc::Op::get_field;instruction.operand=0;break;
    }
    expect_error([&]{abc::verify(exposed_parameter);},"E_BYTECODE");
    expect_error([]{execute("type C=class public property Value:integer read 1;end;begin var instance:=new C;typeof(C).GetProperty('Value').SetValue(instance,2);end.");},"E_ARGUMENT");
    for(const auto target:{"nil","7"})
        expect_error([&]{execute(std::string("type C=class public x:integer;property Value:integer read x write x;end;begin typeof(C).GetProperty('Value').SetValue(")+target+",1);end.");},"E_TARGET");
    expect_error([]{execute("type C=class public x:integer;property Value:integer read x write x;end;begin var instance:=new C;typeof(C).GetProperty('Value').SetValue(instance,'bad');end.");},"E_ARGUMENT");
    expect_error([]{execute("type S=string[3];C=class public x:S;property Value:S read x write x;end;begin var instance:=new C;typeof(C).GetProperty('Value').SetValue(instance,7);end.");},"E_ARGUMENT");
    expect_error([]{execute("type S=string[3];C=class public function Get(n:S):string:=n;property Item[n:S]:string read Get;end;begin var instance:=new C;var indices:=new Object[1];indices[0]:=7;typeof(C).GetProperty('Item').GetValue(instance,indices);end.");},"E_ARGUMENT");
    expect_error([]{execute("type C=class public procedure Put(n:integer;value:integer):=exit;property Item[index:integer]:integer write Put;end;begin var instance:=new C;typeof(C).GetProperty('Item').SetValue(instance,1);end.");},"E_ARGUMENT");
    for(const auto source:{
        "type C=class public x:integer;property Value:integer read x write x;end;begin typeof(C).GetProperty('Value').SetValue(nil);end.",
        "type C=class public x:integer;property Value:integer read x write x;end;begin typeof(C).GetProperty('Value').SetValue(nil,1,2);end."})
        expect_error([&]{(void)abc::compile(source);},"E_TYPE");
    auto writable=abc::compile("type C=class public x:integer;property Value:integer read x write x;end;begin end.");
    if(!writable.instance_properties.empty()){
        writable.instance_properties[0].setter=writable.routines.size();
        expect_error([&]{abc::verify(writable);},"E_BYTECODE");
    }
    const std::string index_prefix="type C=class public function Get(n:integer):integer:=n;property Item[index:integer]:integer read Get;end;begin var instance:=new C;";
    for(const auto call:{
        "typeof(C).GetProperty('Item').GetValue(instance);end.",
        "typeof(C).GetProperty('Item').GetValue(instance,nil);end.",
        "typeof(C).GetProperty('Item').GetValue(instance,new object[0]);end.",
        "typeof(C).GetProperty('Item').GetValue(instance,new object[2]);end.",
        "var indices:=new object[1];indices[0]:='bad';typeof(C).GetProperty('Item').GetValue(instance,indices);end."})
        expect_error([&]{execute(index_prefix+call);},"E_ARGUMENT");
    for(const auto target:{"nil","7"})
        expect_error([&]{execute(index_prefix+"typeof(C).GetProperty('Item').GetValue("+target+",new object[1]);end.");},"E_TARGET");
    auto indexed=abc::compile(index_prefix+"end.");
    require(indexed.instance_properties.size()==1,"Indexed property metadata was not preserved");
    if(!indexed.instance_properties.empty()){
        auto invalid_index=indexed;
        invalid_index.instance_properties[0].indices[0]=abc::Type::real;
        expect_error([&]{abc::verify(invalid_index);},"E_BYTECODE");
    }
    expect_error([]{execute("type C=class public static property Number:integer read 1;end;begin typeof(C).GetProperty('Number').GetValue(nil,new object[1]);end.");},"E_ARGUMENT");
    expect_error([]{execute("type C=class public static x:integer;static property Number:integer write x;end;begin typeof(C).GetProperty('Number').GetValue(nil);end.");},"E_ARGUMENT");
    auto ordered=abc::compile("type C=class public property First:integer read 1;static property Second:integer read 2;end;begin end.");
    require(ordered.instance_properties.size()==1 && ordered.static_properties.size()==1,"Mixed property metadata was not preserved");
    if(!ordered.instance_properties.empty() && !ordered.static_properties.empty()){
        auto duplicate_order=ordered;
        duplicate_order.static_properties[0].declaration_order=duplicate_order.instance_properties[0].declaration_order;
        expect_error([&]{abc::verify(duplicate_order);},"E_BYTECODE");
    }
    expect_error([]{execute("type A=class public property Number:integer read 1;end;B=class(A)public property Number:string read 'two';end;begin typeof(B).GetProperty('Number');end.");},"E_AMBIGUOUS");
    expect_error([]{execute("type A=class public property Number:integer read 1;end;B=class(A)end;begin typeof(B).GetProperty('Number').GetValue(4);end.");},"E_TARGET");
    // Obtaining a typed loader must not read its data file before invocation.
    execute("uses Countries;begin var loader:()->array of Country:=ЗаполнитьМассивСтран;end.");
    execute("uses Countries,System;begin var loader:System.Func<array of Country>:=Countries.ЗаполнитьМассивСтран;end.");
    for(const auto source:{
        "uses Countries;begin var loader:()->integer:=ЗаполнитьМассивСтран;end.",
        "uses Countries;begin var loader:(integer)->array of Country:=Countries.ЗаполнитьМассивСтран;end.",
        "uses Countries;begin var loader:()->array of integer:=Countries.ЗаполнитьМассивСтран;end."})
        expect_error([&]{(void)abc::compile(source);},"E_TYPE");
    for(const auto source:{
        "uses System.Reflection;begin var p:PropertyInfo;Writeln(p.Name);end.",
        "uses Countries;begin Writeln(typeof(Country).GetProperty('missing').Name);end."})
        expect_error([&]{execute(source);},"E_NIL");
    expect_error([]{execute("uses Countries;begin typeof(Country).GetProperty(nil);end.");},"E_ARGUMENT");
    expect_error([]{execute("uses Countries;begin typeof(Country).GetProperty('Название').GetValue(nil);end.");},"E_TARGET");
    expect_error([]{execute("uses Countries;begin typeof(Country).GetProperty('Название').GetValue(4);end.");},"E_TARGET");
    expect_error([]{execute("uses Countries;begin typeof(Country).GetProperty('Название').GetCustomAttributes(typeof(integer),False);end.");},"E_ARGUMENT");
    expect_error([]{execute("uses Countries;begin typeof(Country).GetProperty('Название').IsDefined(nil,False);end.");},"E_NIL");
    expect_error([]{execute("uses Countries;begin var c:=new Country('A','B',1,'C');var a:=new object[1];typeof(Country).GetProperty('Название').GetValue(c,a);end.");},"E_ARGUMENT");
    for(const auto source:{
        "uses Countries;begin var a:Att;Writeln(a.GetHashCode);end.",
        "uses Countries;begin var a:Att;Writeln(a.Equals(nil));end.",
        "uses Countries;begin var a:Att;Writeln(a.Match(nil));end.",
        "uses Countries;begin var a:Att;Writeln(a.TypeId);end.",
        "uses System;begin var a:Attribute;Writeln(a.IsDefaultAttribute);end."})
        expect_error([&]{execute(source);},"E_NIL");
    for(const auto source:{
        "uses System.Reflection;begin var p:=new PropertyInfo;end.",
        "uses Countries;begin typeof(Country).GetProperty(1);end.",
        "uses Countries;begin typeof(Country).GetProperties(1);end.",
        "uses Countries;begin var a:=new Att(1);Writeln(a.TypeId());end.",
        "uses Countries;begin var a:=new Att(1);Writeln(a.GetHashCode(1));end.",
        "uses Countries;begin var p:=typeof(Country).GetProperty('Название');p.Name:='changed';end.",
        "uses Countries;begin Writeln(typeof(Country).GetProperty('Название').Name());end."})
        expect_error([&]{(void)abc::compile(source);},"E_TYPE");
    auto program=abc::compile("uses Countries;begin Writeln(typeof(Country).GetProperty('Название').Name);end.");
    auto invalid_operation=program;
    for(auto& instruction:invalid_operation.code)if(instruction.op==abc::Op::reflection_call)instruction.operand=32768;
    expect_error([&]{abc::verify(invalid_operation);},"E_BYTECODE");
    auto invalid_shape=program;
    for(auto& type:invalid_shape.types)if(type.name==abc::property_info_class_name)type.fields[1].type=abc::Type::string;
    expect_error([&]{abc::verify(invalid_shape);},"E_BYTECODE");
    auto writable_metadata=program;
    for(auto& instruction:writable_metadata.code)if(instruction.op==abc::Op::reflection_call){
        instruction.op=abc::Op::ref_field;instruction.operand=0;break;
    }
    expect_error([&]{abc::verify(writable_metadata);},"E_BYTECODE");
    for(const auto source:{
        "uses Countries;type C=class public x:integer;[Att('bad')]property Number:integer read x;end;begin end.",
        "uses Countries;type C=class public x:integer;[Att(1),Att(2)]property Number:integer read x;end;begin end.",
        "uses Countries;type C=class public x:integer;[Att()]property Number:integer read x;end;begin end.",
        "uses Countries;type C=class public x:integer;[Att(Random(10))]property Number:integer read x;end;begin end."})
        expect_error([&]{(void)abc::compile(source);},"E_TYPE");
    expect_error([]{execute("type C=class public x:integer;property Number:integer write x;end;begin typeof(C).GetProperty('Number').GetValue(nil);end.");},"E_ARGUMENT");
    auto annotated=abc::compile("uses Countries;type C=class public x:integer;[Att(1)]property Number:integer read x;end;begin end.");
    require(annotated.instance_properties.size()==1,"Instance property metadata was not preserved");
    if(!annotated.instance_properties.empty()){
        auto invalid_getter=annotated;
        invalid_getter.instance_properties[0].getter=invalid_getter.routines.size();
        expect_error([&]{abc::verify(invalid_getter);},"E_BYTECODE");
        auto invalid_result=annotated;
        invalid_result.instance_properties[0].type=abc::Type::real;
        expect_error([&]{abc::verify(invalid_result);},"E_BYTECODE");
        auto invalid_attribute=annotated;
        invalid_attribute.instance_properties[0].attributes[0].arguments[0]=std::u16string{u"bad"};
        expect_error([&]{abc::verify(invalid_attribute);},"E_BYTECODE");
    }
    if(!failures)std::cout<<"Property reflection diagnostics and bytecode validation passed\n";
    return failures ? 1 : 0;
}
