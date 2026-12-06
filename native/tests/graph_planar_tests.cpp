#include "abc/core.hpp"
#include "../src/graph_planar.hpp"
#include "../src/number_format.hpp"
#include <limits>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>

int main(){
    try{
        for(const auto body:{
            "var v:=Vect(1,2);var w:=-v",
            "var v:=Vect(1,2);v+=Vect(3,4)",
            "var v:=Vect(1,2);v-=Vect(3,4)",
            "var v:=Vect(1,2);v*=2.0",
            "var v:=Vect(1,2);v/=2.0",
            "var p:=Pnt(1,2);p-=Vect(3,4)",
            "var v:=new Vector()",
            "var v:=Vect(1)",
            "var v:=Vect(1,2);var w:=v.Norm(1)",
            "var v:=GraphWPF.Norm(Vect(1,2))",
            "var v:=GraphWPF.Ortog(Vect(1,2))",
            "var p:=Pnt(1,2)+Pnt(3,4)",
            "var v:=Vector.Add(Pnt(1,2),Vect(3,4))",
            "var v:=Vector.Subtract(Vect(1,2),Pnt(3,4))",
            "var v:=Vector.Divide(Vect(1,2),Vect(3,4))",
            "var v:=Vector.Multiply(Vect(1,2),Pnt(3,4))",
            "var v:=Vector.CrossProduct(Vect(1,2),3)",
            "var v:=Vector.AngleBetween(Vect(1,2),Pnt(3,4))",
            "var v:=Vect(1,2);v.Normalize(1)",
            "var v:=Vect(1,2);v.Negate(1)",
            "var f:(Vector,integer)->Vector:=Vector.Multiply",
            "var f:(integer,integer)->Vector:=Vect",
            "var f:(Vector,Point)->real:=Vector.CrossProduct",
            "Vect(1,2).GetHashCode(1)",
            "var f:Point->boolean:=Vect(1,2).Equals",
            "var f:(Vector,Vector)->integer:=Vector.Equals",
            "Point.Add(Pnt(1,2),Pnt(3,4))",
            "Point.Subtract(Vect(1,2),Pnt(3,4))",
            "var p:=Pnt(1,2);p.Offset(1)",
            "var p:=Pnt(1,2);var f:(integer,integer)->():=p.Offset",
            "var f:(integer,integer)->Point:=Pnt",
            "Point.Parse(1)",
            "Vector.Parse('1,2','3')",
            "var f:integer->Point:=Point.Parse",
            "var f:string->Point:=Vector.Parse",
            "var p:=Pnt(1,2);var f:integer->string:=p.ToString",
            "var p:=Pnt(1,2);var f:()->integer:=p.ToString"}){
            try{(void)abc::compile("uses GraphWPF;begin "+std::string(body)+";end.");
                std::cerr<<"Accepted unsupported original vector form: "<<body<<'\n';return 1;
            }catch(const abc::Error& failure){
                if(failure.code!="E_TYPE" && failure.code!="E_NAME")throw;
            }
        }
        try{(void)abc::compile("uses GraphWPF;function Vect(x,y:real):integer:=42;begin Writeln(Vect(1,2));end.");
            std::cerr<<"Expected source Vect overload ambiguity\n";return 1;
        }catch(const abc::Error& failure){if(failure.code!="E_TYPE")throw;}
        try{(void)abc::compile("uses GraphWPF,LinearAlgebraML;begin var v:Vector:=Vect(3,4);end.");
            std::cerr<<"Last imported Vector must be LinearAlgebraML.Vector\n";return 1;
        }catch(const abc::Error& failure){if(failure.code!="E_TYPE")throw;}
        const auto program=abc::compile("uses GraphWPF,LinearAlgebraML;begin var v:Vector:=new Vector(Arr(1.0,2.0,3.0));var p:GraphWPF.Vector:=GraphWPF.Vect(3,4);Writeln(v.Length,'|',p.Length);end.");
        std::istringstream input;std::ostringstream output;
        if(abc::execute(program,input,output)!=0 || output.str()!="3|5\n"){
            std::cerr<<"Qualified and imported Vector types differ\n";return 1;
        }
        const auto methods=abc::compile("uses GraphWPF;begin var v:=Vect(3,4);v.Normalize;Writeln(v.X,'|',v.Y,'|',real.IsNaN(Vector.AngleBetween(Vect(1e200,0),Vect(1e200,1e200))));end.");
        std::ostringstream method_output;
        if(abc::execute(methods,input,method_output)!=0 || method_output.str()!="0.6|0.8|True\n"){
            std::cerr<<"Vector mutation or infinite angle differs\n";return 1;
        }
        const auto missing=abc::compile("uses GraphWPF;type F=(Vector,Vector)->real;function Argument:F;begin Write('R');Result:=Vector.CrossProduct;end;begin var missing:F;missing.Equals(Argument());end.");
        std::ostringstream trace;
        try{abc::execute(missing,input,trace);std::cerr<<"Expected nil callable Equals failure\n";return 1;}
        catch(const abc::Error& failure){
            if(failure.code!="E_NIL" || trace.str()!="R" || failure.russian.empty() || failure.russian==failure.what()){
                std::cerr<<"Nil callable diagnostic or argument order differs\n";return 1;
            }
        }
        for(const auto owner:{"Point","Vector"}){
            for(const auto& [text,code]:{std::pair{"nil","E_ARGUMENT"},{"''","E_ARGUMENT"},
                {"'1'","E_ARGUMENT"},{"'1,,2'","E_ARGUMENT"},{"'bad,,2'","E_ARGUMENT"},
                {"'1,bad,'","E_ARGUMENT"},{"'1,2,bad'","E_ARGUMENT"},{"'1,2,'","E_ARGUMENT"},
                {"'bad,'","E_ARGUMENT"},{"'bad,2'","E_FORMAT"},{"'bad'","E_FORMAT"},
                {"'1;2'","E_FORMAT"},{"'1,bad,3'","E_FORMAT"},{"'1, 2x'","E_FORMAT"},
                {"'-Infinity,+Infinity'","E_FORMAT"},{"'1.2e309,2'","E_OVERFLOW"}}){
                const auto parsed=abc::compile("uses GraphWPF;begin var p:="+std::string(owner)+".Parse("+text+");end.");
                std::ostringstream unused;
                try{abc::execute(parsed,input,unused);std::cerr<<"Accepted malformed coordinate text\n";return 1;}
                catch(const abc::Error& failure){
                    if(failure.code!=code || failure.russian.empty() || failure.russian==failure.what())throw;
                }
            }
        }
        const auto saved_parser=abc::compile("uses GraphWPF;\nvar parse:string->Point:=Point.Parse;\nbegin\n  var p:=parse('bad');\nend.");
        try{std::ostringstream unused;abc::execute(saved_parser,input,unused);return 1;}
        catch(const abc::Error& failure){if(failure.code!="E_FORMAT" || failure.location.line!=4)throw;}
        for(const bool cancel:{false,true}){
            abc::ExecutionOptions options;options.instruction_limit=cancel ? 4096 : 16;
            if(cancel)options.cancelled=[] {return true;};
            try{(void)abc::parse_graph_planar(std::u16string(512,u' '),{},options);return 1;}
            catch(const abc::Error& failure){
                if(failure.code!=(cancel ? "E_CANCELLED" : "E_LIMIT") || failure.russian.empty())throw;
            }
        }
        abc::NumberFormatSettings oversized_format;oversized_format.nan=std::u16string(524289,u'N');
        auto coordinate=std::make_shared<abc::Cell>();coordinate->type=abc::Type::real;
        coordinate->value=std::numeric_limits<double>::quiet_NaN();
        abc::Aggregate oversized_point;oversized_point.items={coordinate,coordinate};
        try{(void)abc::graph_planar_text(oversized_point,oversized_format,{});return 1;}
        catch(const abc::Error& failure){if(failure.code!="E_LIMIT" || failure.russian.empty())throw;}
        return 0;
    }catch(const abc::Error& failure){std::cerr<<abc::format_diagnostic(failure,"GraphWPF vector");return 1;}
}
