#include "abc/core.hpp"
#include "../src/collections_text.hpp"
#include "../src/runtime_values.hpp"
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
template<class F>void error(F action,std::string_view code){
    try{action();check(false,"Expected endpoint formatting error");}
    catch(const abc::Error& e){if(e.code!=code || e.russian.empty()){++failures;std::cerr<<code<<": "<<e.code<<' '<<e.what()<<'\n';}}
}
}
int main(){
    for(const auto call:{"items.ToString","saved()","items.Print","items.Println"}){
        const auto source=std::string("uses Collections;begin var items:=new Collections.Stack<Object>;items.Push(nil);var saved:()->string:=items.ToString;")
            +(std::string_view(call).find("Print")!=std::string_view::npos ? std::string(call)+";" : "Writeln("+std::string(call)+");")+"end.";
        auto p=abc::compile(source);std::istringstream in;std::ostringstream out;
        error([&]{abc::execute(p,in,out);},"E_NIL");
        check(out.str().empty(),"Nil Stack element must fail before collection output");
    }
    for(const auto family:{"Stack","Queue"})for(const bool boxed:{false,true}){
        const auto source=std::string("uses Collections;type R=record function ToString:string;override;begin while True do begin end;end;end;begin var item:R;var items:=new Collections.")
            +family+"<"+(boxed ? "Object" : "R")+">;items."+(std::string_view(family)=="Stack" ? "Push" : "Enqueue")
            +"(item);var saved:()->string:=items.ToString;Writeln(saved());end.";
        auto p=abc::compile(source);std::istringstream in;std::ostringstream out;
        abc::ExecutionOptions options;options.instruction_limit=2000;
        error([&]{abc::execute(p,in,out,options);},"E_LIMIT");
        std::size_t polls=0;options.instruction_limit=1000000;options.cancelled=[&]{return ++polls>2;};
        error([&]{abc::execute(p,in,out,options);},"E_CANCELLED");
    }
    auto broken=abc::compile("uses Collections;type R=record function ToString:string;override;begin Write('callback');var zero:=0;Result:=(1 div zero).ToString;end;end;begin var item:R;var items:=new Collections.Queue<R>;items.Enqueue(item);items.Print;end.");
    std::istringstream in;std::ostringstream out;
    error([&]{abc::execute(broken,in,out);},"E_DIV_ZERO");
    check(out.str()=="callback","Record callback failure must preserve its output without partial collection text");
    for(const auto family:{"DynArray","SimpleSet","LinkedList"}){
        const auto add=std::string_view(family)=="LinkedList" ? "AddLast" : "Add";
        auto missing=abc::compile(std::string("uses Collections;begin var items:=new Collections.")+family+"<Object>;items."+add+"(nil);Writeln(items.ToString);end.");
        std::istringstream source;std::ostringstream sink;
        error([&]{abc::execute(missing,source,sink);},"E_NIL");
        check(sink.str().empty(),"Nil collection Object must fail before collection output");
        auto looping=abc::compile(std::string("uses Collections;type R=record function ToString:string;override;begin while True do begin end;end;end;begin var item:R;var items:=new Collections.")
            +family+"<R>;items."+add+"(item);var saved:()->string:=items.ToString;Writeln(saved());end.");
        abc::ExecutionOptions options;options.instruction_limit=2000;
        error([&]{abc::execute(looping,source,sink,options);},"E_LIMIT");
        std::size_t polls=0;options.instruction_limit=1000000;options.cancelled=[&]{return ++polls>2;};
        error([&]{abc::execute(looping,source,sink,options);},"E_CANCELLED");
    }
    for(const auto source:{"uses Collections;begin var items:=new Collections.AssocArray<Object,integer>;items[nil]:=1;Writeln(items.ToString);end.",
        "uses Collections;begin var items:=new Collections.AssocArray<integer,Object>;items[1]:=nil;Writeln(items.ToString);end."}){
        auto p=abc::compile(source);std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(p,input,output);},"E_NIL");
        check(output.str().empty(),"Nil AssocArray key/value must fail before collection output");
    }
    const std::string contract="type IValue=interface function ReadValue:integer;end;";
    for(const auto family:{"Stack","Queue","DynArray","SimpleSet","LinkedList"}){
        const auto name=std::string_view(family);
        const auto add=name=="Stack" ? "Push" : name=="Queue" ? "Enqueue" : name=="LinkedList" ? "AddLast" : "Add";
        auto missing=abc::compile("uses Collections;"+contract+"begin var items:=new Collections."+family+"<IValue>;items."+add+"(nil);Writeln(items.ToString);end.");
        std::istringstream input;std::ostringstream output;
        if(name=="Queue"){
            abc::execute(missing,input,output);check(output.str()==" \n","Nil interface Queue concatenation must be empty plus separator");
        }else error([&]{abc::execute(missing,input,output);},"E_NIL");
        auto looping=abc::compile("uses Collections;"+contract+"R=record(IValue)public function ReadValue:integer:=0;function ToString:string;override;begin while True do begin end;end;end;begin var item:R;var items:=new Collections."+family+"<IValue>;items."+add+"(item);var saved:()->string:=items.ToString;Writeln(saved());end.");
        abc::ExecutionOptions options;options.instruction_limit=2000;
        error([&]{abc::execute(looping,input,output,options);},"E_LIMIT");
        std::size_t polls=0;options.instruction_limit=1000000;options.cancelled=[&]{return ++polls>2;};
        error([&]{abc::execute(looping,input,output,options);},"E_CANCELLED");
    }
    for(const auto suffix:{"IValue,integer>;items[nil]:=1;","integer,IValue>;items[1]:=nil;"}){
        auto missing=abc::compile("uses Collections;"+contract+"begin var items:=new Collections.AssocArray<"+suffix+"Writeln(items.ToString);end.");
        std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(missing,input,output);},"E_NIL");
    }
    for(const auto family:{"Stack","Queue","DynArray","SimpleSet","LinkedList"})
        for(const auto element:{"array of integer","Tuple<integer,string>","List<integer>","StringBuilder","System.Type"}){
            const auto name=std::string(family);
            const auto add=name=="Stack" ? "Push" : name=="Queue" ? "Enqueue" : name=="LinkedList" ? "AddLast" : "Add";
            auto missing=abc::compile("uses System,System.Text,System.Collections.Generic,Collections;type Element="+std::string(element)+";begin var value:Element:=nil;var items:=new Collections."+family+"<Element>;items."+add+"(value);var saved:()->string:=items.ToString;Writeln(saved());end.");
            std::istringstream input;std::ostringstream output;
            if(name=="Queue"){
                abc::execute(missing,input,output);check(output.str()==" \n","Queue concatenates nil framework elements as empty text");
            }else error([&]{abc::execute(missing,input,output);},"E_NIL");
        }
    for(const auto suffix:{"Element,integer>;items[value]:=1;","integer,Element>;items[1]:=value;"}){
        auto missing=abc::compile("uses Collections;type Element=array of integer;begin var value:Element;var items:=new Collections.AssocArray<"+std::string(suffix)+"Writeln(items.ToString);end.");
        std::istringstream input;std::ostringstream output;error([&]{abc::execute(missing,input,output);},"E_NIL");
    }
    for(const auto family:{"Stack","DynArray"}){
        const auto add=std::string_view(family)=="Stack" ? "Push" : "Add";
        const auto looping=abc::compile("uses System,Collections;type R=record function ToString:string;override;begin while True do begin end;end;end;Pair=Tuple<R,integer>;begin var item:R;var items:=new Collections."+std::string(family)+"<Pair>;items."+add+"(Tuple.Create(item,1));var saved:()->string:=items.ToString;Writeln(saved());end.");
        abc::ExecutionOptions options;options.instruction_limit=2000;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(looping,input,output,options);},"E_LIMIT");
        std::size_t polls=0;options.instruction_limit=1000000;options.cancelled=[&]{return ++polls>2;};
        error([&]{abc::execute(looping,input,output,options);},"E_CANCELLED");
    }
    {
        const auto program=abc::compile("uses Collections;begin var integers:=new Collections.Stack<integer>;var strings:=new Collections.Stack<string>;end.");
        abc::Type integerStack=abc::Type::invalid,stringStack=abc::Type::invalid;
        for(std::size_t n=0;n<program.types.size();++n)if(program.types[n].kind==abc::CompoundKind::stack){
            if(program.types[n].element==abc::Type::integer)integerStack=static_cast<abc::Type>(64+n);
            if(program.types[n].element==abc::Type::string)stringStack=static_cast<abc::Type>(64+n);
        }
        abc::Values values{program,100};values.location={0,17,4};abc::ExecutionOptions options;
        auto target=std::get<std::shared_ptr<abc::Aggregate>>(values.zero(integerStack,true));
        for(std::int32_t n=1;n<=3;++n)values.append_endpoint(target,n);
        std::size_t charged=0;values.charge_native=[&]{if(++charged>=3)throw abc::runtime_error(abc::RuntimeError::instruction_limit,values.location);};
        error([&]{abc::collections_text(values,target,integerStack,options);},"E_LIMIT");
        check(values.collection_text_depth==0 && values.location.line==17,"Failed native rendering restores depth and location");
        values.charge_native={};
        check(abc::collections_text(values,target,integerStack,options)==u"3 2 1 ","Native text can be retried after a budget failure");
        error([&]{abc::collections_text(values,std::int32_t{1},integerStack,options);},"E_BYTECODE");
        error([&]{abc::collections_text(values,target,abc::Type::integer,options);},"E_BYTECODE");
        auto invalid=std::make_shared<abc::Aggregate>();invalid->type=integerStack;
        error([&]{abc::collections_text(values,invalid,integerStack,options);},"E_BYTECODE");
        auto strings=std::get<std::shared_ptr<abc::Aggregate>>(values.zero(stringStack,true));
        values.append_endpoint(strings,std::u16string(1'048'576,u'x'));
        error([&]{abc::collections_text(values,strings,stringStack,options);},"E_LIMIT");
        check(values.collection_text_depth==0,"All native rendering failures release the depth guard");
    }
    {
        const auto cyclic=abc::compile("uses Collections;type LoopingValue=class public owner:Collections.Queue<LoopingValue>;function ToString:string;override;begin Result:=owner.ToString;end;end;begin var queue:=new Collections.Queue<LoopingValue>;var entry:=new LoopingValue;entry.owner:=queue;queue.Enqueue(entry);Writeln(queue.ToString);end.");
        abc::ExecutionOptions options;options.instruction_limit=1000000;std::istringstream input;std::ostringstream output;
        error([&]{abc::execute(cyclic,input,output,options);},"E_LIMIT");
        check(output.str().empty(),"A recursive collection ToString fails before console output");
    }
    if(!failures)std::cout<<"Collections nested/framework text, nil policies, saved callbacks, shared limits and cancellation verified\n";
    return failures ? 1 : 0;
}
