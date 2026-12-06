#include "abc/core.hpp"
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
            "var p:=Pnt(1,2)+Pnt(3,4)"}){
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
        return 0;
    }catch(const abc::Error& failure){std::cerr<<abc::format_diagnostic(failure,"GraphWPF vector");return 1;}
}
