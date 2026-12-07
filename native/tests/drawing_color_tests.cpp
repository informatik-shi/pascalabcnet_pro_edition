#include "abc/core.hpp"
#include <algorithm>
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool value,const char* message){if(!value){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view code){
    try{action();check(false,"Expected drawing color error");}
    catch(const abc::Error& failure){
        if(failure.code!=code || failure.russian.empty()){
            ++failures;std::cerr<<"Expected "<<code<<", received "<<failure.code<<": "<<failure.what()<<'\n';
        }
    }
}
}
int main(){
    for(const auto body:{"var c:=RGB(1,2,3);c.R:=5","RGB(1,2)",
        "var f:(integer,integer,integer)->Color:=RGB","var c:=RGB(1,2,3);c.ToArgb(1)"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphABC,GraphWPF;begin var c:=RGB(1,2,3);end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphABC,GraphWPF;begin var a:GraphABC.Color:=GraphWPF.RGB(1,2,3);end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphABC;begin Writeln('before');Line(1,2,3,4);end.");},"E_UNSUPPORTED");
    error([&]{(void)abc::compile("uses GraphWPF,GraphABC;begin var p:Point:=GraphWPF.Pnt(1,2);end.");},"E_TYPE");
    for(const auto body:{"clRed:=RGB(1,2,3)","clRed()","const saved=clRed;begin saved:=clBlue;end",
        "var c:integer:=GraphABC.clRed"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphABC;const saved=clMoneyGreen;begin end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphABC;begin clMoneyGreen();end.");},"E_TYPE");
    for(const auto body:{"c.GetHashCode(1)","var f:integer->integer:=c.GetHashCode"})
        error([&]{(void)abc::compile("uses GraphABC;begin var c:=clRed;"+std::string(body)+";end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphABC;begin var c:=clRed;c.GetHashCode&<integer>();end.");},"E_UNSUPPORTED");
    for(const auto body:{"c.Equals()","c.Equals(c,c)","var f:Color->boolean:=c.Equals","Color.Equals(c)",
        "var f:(Color,Color)->boolean:=Color.Equals"})
        error([&]{(void)abc::compile("uses GraphABC;begin var c:=clRed;"+std::string(body)+";end.");},"E_TYPE");
    for(const auto body:{"Color.Red:=clBlue","Color.Red()","Color.Empty:=clRed","var f:()->Color:=Color.Red"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    for(const auto name:{"clAliceBlue","clAntiqueWhite","clAqua"})
        error([&]{(void)abc::compile("uses GraphABC;begin var c:="+std::string(name)+";end.");},"E_NAME");
    error([&]{(void)abc::compile("uses GraphABC,GraphWPF;begin var c:=Color.Red;end.");},"E_NAME");
    struct ColorErrorCase {const char* expression;const char* english;const char* russian;};
    const ColorErrorCase color_errors[]{
#include "drawing_color_errors.inc"
    };
    for(const auto& item:color_errors){
        const auto program=abc::compile("uses GraphABC;begin var c:="+std::string(item.expression)+";end.");
        try{std::istringstream input;std::ostringstream output;abc::execute(program,input,output);check(false,"Expected Color.FromArgb range error");}
        catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && std::string_view(failure.what())==item.english
            && failure.russian==item.russian,"FromArgb bilingual message differs from original");}
    }
    for(const auto body:{"Color.FromArgb()","Color.FromArgb(1,2,3,4,5)","Color.FromArgb(1.0,2,3)","Color.FromArgb(1,nil)",
        "var f:(byte,byte,byte)->Color:=Color.FromArgb"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphABC;const c=Color.FromArgb(1,2,3);begin end.");},"E_TYPE");
    const auto ordered=abc::compile("uses GraphABC;function Mark(i:integer):integer;begin Write(i);Result:=-1;end;"
        "begin var c:=Color.FromArgb(Mark(0),Mark(1),Mark(2),Mark(3));end.");
    {std::istringstream input;std::ostringstream output;
        try{abc::execute(ordered,input,output);check(false,"Expected ordered FromArgb error");}
        catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && output.str()=="0123"
            && std::string_view(failure.what())==color_errors[3].english,"FromArgb validates before all arguments or in wrong channel order");}}
    const auto saved_failure=abc::compile("uses GraphABC;\nvar create:(integer,integer,integer)->Color:=Color.FromArgb;\nbegin\n var c:=create(1,256,3);\nend.");
    {std::istringstream input;std::ostringstream output;
        try{abc::execute(saved_failure,input,output);check(false,"Expected saved FromArgb error");}
        catch(const abc::Error& failure){check(failure.code=="E_ARGUMENT" && failure.location.line==4,"Saved FromArgb reports wrong invocation line");}}
    const auto hashing=abc::compile("uses GraphABC;begin for var i:=1 to 100 do Writeln(clRed.GetHashCode);end.");
    abc::ExecutionOptions hash_limit;hash_limit.instruction_limit=64;
    error([&]{std::istringstream input;std::ostringstream output;abc::execute(hashing,input,output,hash_limit);},"E_LIMIT");
    const auto reused=abc::compile("uses GraphABC;function ReadColor:Color;begin Result:=clMoneyGreen;end;"
        "begin Writeln(ReadColor);clMoneyGreen:=clRed;Writeln(ReadColor);end.");
    for(unsigned n=0;n<2;++n){std::istringstream input;std::ostringstream output;
        check(abc::execute(reused,input,output)==0 && output.str()=="Color [A=255, R=192, G=220, B=192]\nColor [Red]\n",
            "GraphABC mutable color must be shared across calls and reset between executions");}
    const auto typed=abc::compile("uses GraphABC;begin var c:=RGB(1,2,3);var channel:=c.R;var extracted:=GetRed(c);Writeln(channel,'|',extracted);end.");
    const auto channel=std::find_if(typed.locals.begin(),typed.locals.end(),[](const auto& value){return value.name=="channel";});
    const auto extracted=std::find_if(typed.locals.begin(),typed.locals.end(),[](const auto& value){return value.name=="extracted";});
    check(channel!=typed.locals.end() && channel->type==abc::Type::byte,"Color.R must have a known Byte type");
    check(extracted!=typed.locals.end() && extracted->type==abc::Type::integer,"GetRed must have a known Integer type");
    {const auto narrowed=abc::compile("uses GraphABC;var calls:=0;function Next:integer;begin calls+=1;Result:=256+calls;end;"
        "begin var f:function(r,g,b:byte):Color:=RGB;var value:integer:=257;"
        "Writeln(RGB(-1,256,257),'|',f(value,value,value));Writeln(RGB(Next(),Next(),Next()),'|',calls);end.");
        std::istringstream input;std::ostringstream output;check(abc::execute(narrowed,input,output)==0
            && output.str()=="Color [A=255, R=255, G=0, B=1]|Color [A=255, R=1, G=1, B=1]\nColor [A=255, R=1, G=2, B=3]|3\n",
            "Integer color arguments must narrow once in source order without changing saved Byte signatures");}
    for(const auto body:{"RGB(1.5,0,0)","RGB(Single(1.5),0,0)","RGB(BigInteger.Parse('1'),0,0)","RGB(true,0,0)","RGB('A',0,0)"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    std::istringstream input;std::ostringstream output;check(abc::execute(typed,input,output)==0 && output.str()=="1|1\n","Typed color getters differ");
    abc::ExecutionOptions limited;limited.output_limit=1;error([&]{std::ostringstream sink;abc::execute(typed,input,sink,limited);},"E_LIMIT");
    abc::ExecutionOptions cancelled;cancelled.cancelled=[] {return true;};error([&]{std::ostringstream sink;abc::execute(typed,input,sink,cancelled);},"E_CANCELLED");
    if(failures)return 1;std::cout<<"Drawing.Color types, signatures, unsupported APIs and budgets passed\n";return 0;
}
