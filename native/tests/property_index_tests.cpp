#include "abc/core.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <sstream>

int main(int argc,char** argv){
    bool setters=false,enums=false,lookup=false;
    for(int index=1;index<argc;++index){
        const std::string_view option=argv[index];
        if(option=="--setters" && !setters)setters=true;
        else if(option=="--enums" && !enums)enums=true;
        else if(option=="--lookup" && !lookup)lookup=true;
        else {std::cerr<<"Unexpected conversion test arguments\n";return 1;}
    }
    if(lookup && setters){std::cerr<<"Lookup and setter modes cannot be combined\n";return 1;}
    constexpr std::array<std::pair<std::string_view,std::string_view>,14> types{{
        {"boolean","True"},{"char","'A'"},{"shortint","shortint(1)"},{"byte","byte(1)"},
        {"smallint","smallint(1)"},{"word","word(1)"},{"integer","integer(1)"},
        {"longword","longword(1)"},{"int64","int64(1)"},{"uint64","uint64(1)"},
        {"single","single(1)"},{"real","real(1)"},{"Shade","ShadeGreen"},{"OtherShade","OtherGreen"}}};
    std::ifstream reference(lookup ? "reflection-index-lookup.out" : enums ? (setters ? "reflection-enum-values.out" : "reflection-enum-indices.out")
        : (setters ? "reflection-value-widening.out" : "reflection-index-widening.out"));
    if(!reference){std::cerr<<"Source property conversion reference was not found\n";return 1;}
    int failures=0,count=0;
    std::string line;
    while(std::getline(reference,line)){
        if(!line.empty() && line.back()=='\r')line.pop_back();
        const auto arrow=line.find('>'),separator=line.find('|');
        if(arrow==line.npos || separator==line.npos || arrow>=separator){++failures;continue;}
        const auto from=line.substr(0,arrow),target=line.substr(arrow+1,separator-arrow-1),expected=line.substr(separator+1);
        const auto input_type=std::find_if(types.begin(),types.end(),[&](const auto& item){return item.first==from;});
        const auto target_type=std::find_if(types.begin(),types.end(),[&](const auto& item){return item.first==target;});
        if(input_type==types.end() || target_type==types.end()){++failures;continue;}
        ++count;
        const auto prefix=std::string("uses System;type Shade=(ShadeRed,ShadeGreen);OtherShade=(OtherRed,OtherGreen);");
        const auto index_source=prefix+"C=class public function Get(n:"
            +target+"):"+target+":=n;property Item[index:"+target+"]:"+target
            +" read Get;end;begin var instance:=new C;var indices:=new object[1];indices[0]:="
            +std::string(input_type->second)+";Writeln(typeof(C).GetProperty('Item').GetValue(instance,indices).GetType.Name);end.";
        const auto value_source=prefix+"C=class public stored:"
            +target+";property Item:"+target+" read stored write stored;end;begin var instance:=new C;"
            +"var value:Object:="+std::string(input_type->second)+";typeof(C).GetProperty('Item').SetValue(instance,value);"
            +"Writeln(typeof(C).GetProperty('Item').GetValue(instance).GetType.Name);end.";
        const auto lookup_source=prefix+"C=class public function Get(n:"+target+"):"+target
            +":=n;property Item[n:"+target+"]:"+target+" read Get;end;begin var filters:=new System.Type[1];filters[0]:=typeof("
            +from+");var p:=typeof(C).GetProperty('Item',filters);if p=nil then Writeln('nil') else Writeln(p.GetIndexParameters[0].ParameterType.Name);end.";
        try{
            const auto program=abc::compile(lookup ? lookup_source : setters ? value_source : index_source);
            std::istringstream input;std::ostringstream output;
            abc::execute(program,input,output);
            if(expected=="ArgumentException" || output.str()!=expected+"\n"){
                ++failures;std::cerr<<line<<" -> "<<output.str();
            }
        }catch(const abc::Error& error){
            if(expected!="ArgumentException" || error.code!="E_ARGUMENT" || error.russian.empty()){
                ++failures;std::cerr<<line<<" -> "<<error.code<<": "<<error.what()<<'\n';
            }
        }
    }
    const auto expected_count=enums || lookup ? 196 : 144;
    if(count!=expected_count){++failures;std::cerr<<"Expected "<<expected_count<<" source conversions, read "<<count<<'\n';}
    std::cout<<count<<" source "<<(lookup ? "property lookup" : setters ? "property value" : "index")<<" conversions checked, "<<failures<<" failures\n";
    return failures ? 1 : 0;
}
