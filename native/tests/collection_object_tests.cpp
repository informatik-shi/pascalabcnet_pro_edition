#include "abc/core.hpp"
#include <array>
#include <iostream>
#include <sstream>

namespace {
int failures=0;
void check(bool condition,const char* message){if(!condition){++failures;std::cerr<<message<<'\n';}}
struct Family{std::string_view source,target,constructor;};
}
int main(){
    for(const auto& family:std::array{
        Family{"HashSet<integer>","HashSet<real>","new L"},Family{"SortedSet<integer>","SortedSet<real>","new L"},
        Family{"Dictionary<string,integer>","Dictionary<string,real>","new L"},
        Family{"SortedDictionary<string,integer>","SortedDictionary<string,real>","new L"},
        Family{"SortedList<string,integer>","SortedList<string,real>","new L"}}){
        const auto source="type L="+std::string(family.source)+";R="+std::string(family.target)
            +";begin var original:="+std::string(family.constructor)+";var value:Object:=original;var wrong:=R(value);end.";
        std::optional<abc::Program> program;
        try{program=abc::compile(source);}
        catch(const abc::Error& caught){check(false,"Collection cast program must compile");std::cerr<<family.source<<": "<<caught.what()<<'\n';continue;}
        std::istringstream input;std::ostringstream output;
        try{abc::execute(*program,input,output);check(false,"Closed collection cast must fail");}
        catch(const abc::Error& caught){
            if(caught.code!="E_CAST" || caught.russian.empty()){
                check(false,"Wrong collection cast error");std::cerr<<family.source<<": "<<caught.what()<<'\n';
            }
        }
    }
    if(!failures)std::cout<<"Five Object set/dictionary families reject incompatible closed element types with bilingual cast errors\n";
    return failures ? 1 : 0;
}
