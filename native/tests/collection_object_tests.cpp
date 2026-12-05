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
        Family{"SortedList<string,integer>","SortedList<string,real>","new L"},
        Family{"Collections.Stack<integer>","Collections.Stack<real>","new L"},
        Family{"Collections.Queue<integer>","Collections.Queue<real>","new L"},
        Family{"Collections.DynArray<integer>","Collections.DynArray<real>","new L"},
        Family{"Collections.SimpleSet<integer>","Collections.SimpleSet<real>","new L"},
        Family{"Collections.AssocArray<integer,integer>","Collections.AssocArray<integer,real>","new L"},
        Family{"Collections.LinkedList<integer>","Collections.LinkedList<real>","new L"},
        Family{"Collections.SingleNode<integer>","Collections.SingleNode<real>","new L(1,nil)"},
        Family{"Collections.LinkedListNode<integer>","Collections.LinkedListNode<real>","new L(1,nil,nil)"}}){
        const auto source="uses Collections;type L="+std::string(family.source)+";R="+std::string(family.target)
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
        const auto nilSource="uses Collections;type L="+std::string(family.source)+";begin var missing:L;var boxed:Object:=missing;var back:=L(boxed);Writeln(boxed=nil,'|',back=nil);end.";
        std::istringstream nilInput;std::ostringstream nilOutput;abc::execute(abc::compile(nilSource),nilInput,nilOutput);
        check(nilOutput.str()=="True|True\n","Native reference nil values roundtrip through Object");
    }
    for(const auto body:{"Writeln(boxed)","Writeln(ObjectToString(boxed))"}){
        const auto unsupported=abc::compile("uses Collections;begin var entry:=new SingleNode<integer>(1,nil);var boxed:Object:=entry;"+std::string(body)+";end.");
        std::istringstream input;std::ostringstream output;
        try{abc::execute(unsupported,input,output);check(false,"Node property rendering must stay explicitly unsupported");}
        catch(const abc::Error& caught){check(caught.code=="E_UNSUPPORTED" && !caught.russian.empty(),"Node rendering limitation is bilingual");}
    }
    for(const auto call:{"boxed.ToString", "Writeln(boxed)"}){
        const auto looping=abc::compile("uses Collections;type Probe=class public function ToString:string;override;begin while True do begin end;end;end;begin var values:=new Collections.Stack<Probe>;values.Push(new Probe);var boxed:Object:=values;"+std::string(call)+";end.");
        abc::ExecutionOptions options;options.instruction_limit=2000;std::istringstream input;std::ostringstream output;
        try{abc::execute(looping,input,output,options);check(false,"Object container callback must honor instruction budget");}
        catch(const abc::Error& caught){check(caught.code=="E_LIMIT" && !caught.russian.empty(),"Object container callback limit is bilingual");}
        std::size_t polls=0;options.instruction_limit=1000000;options.cancelled=[&]{return ++polls>500;};
        try{abc::execute(looping,input,output,options);check(false,"Object container callback must honor cancellation");}
        catch(const abc::Error& caught){check(caught.code=="E_CANCELLED" && !caught.russian.empty(),"Object container cancellation is bilingual");}
    }
    if(!failures)std::cout<<"Object collection/reference casts, nil roundtrips, rendering limits and remaining node diagnostics verified\n";
    return failures ? 1 : 0;
}
