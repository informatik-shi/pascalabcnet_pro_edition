#include "abc/core.hpp"
#include <algorithm>
#include <iostream>
#include <sstream>
namespace {
int failures=0;
void check(bool value,const char* message){if(!value){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view code){try{action();check(false,"Expected Drawing.Point diagnostic");}
    catch(const abc::Error& failure){check(failure.code==code && !failure.russian.empty(),"Wrong Drawing.Point diagnostic");}}
}
int main(){
    const auto program=abc::compile("uses GraphABC;var calls:=0;function Next:integer;begin calls+=1;Result:=calls;end;"
        "begin var p:=Pnt(Next(),Next());var copy:=p;p.X:=3;var saved:function:string:=p.ToString;"
        "p.Offset(p);Writeln(copy.ToString,'|',p.ToString,'|',saved(),'|',calls);"
        "p:=new Point(integer.MinValue,integer.MaxValue);p.Offset(-1,1);Writeln(p.ToString,'|',p.GetHashCode);end.");
    const auto local=std::find_if(program.locals.begin(),program.locals.end(),[](const auto& value){return value.name=="p";});
    check(local!=program.locals.end() && abc::compound(local->type) && program.types[static_cast<unsigned>(local->type)-64].name=="$drawing_point",
        "Drawing.Point must be a distinct statically known type");
    for(unsigned n=0;n<2;++n){std::istringstream input;std::ostringstream output;check(abc::execute(program,input,output)==0
        && output.str()=="{X=1,Y=2}|{X=6,Y=4}|{X=3,Y=2}|2\n{X=2147483647,Y=-2147483648}|-1\n","Drawing.Point copying, evaluation, snapshot or unchecked Offset differs");}
    for(const auto body:{"var p:=Pnt(1.0,2)","var p:=new Point(1.0,2)","var p:=Pnt(1,2);p.IsEmpty:=true",
        "var p:=Pnt(1,2);p.X()","var p:=Pnt(1,2);p.Offset(1.0,2)","var p:=Pnt(1,2);var f:Point->boolean:=p.Equals",
        "var p:=new Point(Pnt(1,2))","var f:()->Point:=Pnt"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphABC,GraphWPF;begin var p:GraphABC.Point:=GraphWPF.Pnt(1,2);end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphABC;function Pnt(x,y:integer):string:='user';begin var p:=Pnt(1,2);end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphABC;procedure Change(var n:integer);begin n+=1;end;begin var p:=Pnt(1,2);Change(p.X);end.");},"E_TYPE");
    (void)abc::compile("uses GraphWPF,GraphABC;begin var make:=Pnt;var p:GraphABC.Point:=make(1,2);end.");
    {const auto statics=abc::compile("uses GraphABC;type Pixel=Point;const zero=Pixel.Empty;begin var p:=Point.Empty;p.X:=7;"
        "var same:(object,object)->boolean:=Pixel.Equals;var standard:(object,object)->boolean:=object.Equals;"
        "Writeln(zero.ToString,'|',Point.Empty.X,'|',p.X,'|',same.Equals(standard),'|',same(zero,new Point));end.");
        std::istringstream input;std::ostringstream output;check(abc::execute(statics,input,output)==0
            && output.str()=="{X=0,Y=0}|0|7|True|True\n","Point.Empty copies, constant aliases or inherited static Equals differ");}
    for(const auto body:{"Point.Empty:=Pnt(1,2)","Point.Empty()","Point.Equals(Pnt(1,2))","var f:(Point,Point)->boolean:=Point.Equals"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphABC;const zero=new Point;begin end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphABC;const zero=new Point(1,2);begin end.");},"E_TYPE");
    {const auto tuples=abc::compile("uses GraphABC;var calls:=0;function Next:Point;begin calls+=1;Result:=Pnt(calls,calls+1);end;"
        "begin var first:(integer,integer):=Next();var p:Point:=first;var second:(integer,integer):=p;"
        "Writeln(first.Item1,'|',first.Item2,'|',p.ToString,'|',calls,'|',object(first)=object(second),'|',first.Equals(second));end.");
        std::istringstream input;std::ostringstream output;check(abc::execute(tuples,input,output)==0
            && output.str()=="1|2|{X=1,Y=2}|1|False|True\n","Point tuple conversion evaluation or allocation differs");}
    {const auto nil_tuple=abc::compile("uses GraphABC;begin var missing:(integer,integer):=nil;var p:Point:=missing;end.");
        error([&]{std::istringstream input;std::ostringstream output;abc::execute(nil_tuple,input,output);},"E_NIL");}
    for(const auto body:{"var p:Point:=(1,2)","var pair:=(byte(1),byte(2));var p:Point:=pair",
        "var pair:=(int64(1),int64(2));var p:Point:=pair","var p:Point:=nil","var pair:(int64,int64):=Pnt(1,2)"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    {const auto scaled=abc::compile("uses GraphABC;var p:=Pnt(3,5);calls:=0;function Factor:real;begin calls+=1;p.X:=99;Result:=0.5;end;"
        "begin Writeln((p*Factor()).ToString,'|',p.ToString,'|',calls,'|',(Pnt(-1,-3)*0.5).ToString);end.");
        std::istringstream input;std::ostringstream output;check(abc::execute(scaled,input,output)==0
            && output.str()=="{X=2,Y=2}|{X=99,Y=5}|1|{X=0,Y=-2}\n","Point scale snapshot, evaluation or ties-to-even differs");}
    for(const auto body:{"Pnt(integer.MaxValue,0)*2.0","Pnt(0,integer.MinValue)*-2.0", "Pnt(1,-1)*real.NaN",
        "Pnt(1,-1)*real.PositiveInfinity","Pnt(0,0)*real.PositiveInfinity"})
        error([&]{std::istringstream input;std::ostringstream output;abc::execute(abc::compile("uses GraphABC;begin var p:="+std::string(body)+";end."),input,output);},"E_OVERFLOW");
    for(const auto body:{"var p:=0.5*Pnt(1,3)","var pair:=(1,3);var p:=pair*0.5", "var p:=Pnt(1,3)*BigInteger.Parse('2')"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    {const auto metadata=abc::compile("uses GraphABC;begin var properties:=typeof(Point).GetProperties;"
        "var x:=typeof(Point).GetProperty('X');Writeln(properties.Length,'|',x.CanWrite,'|',x.PropertyType);end.");
        std::istringstream input;std::ostringstream output;check(abc::execute(metadata,input,output)==0 && output.str()=="3|True|System.Int32\n",
            "Drawing.Point property metadata differs");}
    const auto loop=abc::compile("uses GraphABC;begin for var i:=1 to 1000 do Writeln(Pnt(i,-i).GetHashCode);end.");
    abc::ExecutionOptions limited;limited.instruction_limit=64;
    error([&]{std::istringstream input;std::ostringstream output;abc::execute(loop,input,output,limited);},"E_LIMIT");
    abc::ExecutionOptions cancelled;cancelled.cancelled=[] {return true;};
    error([&]{std::istringstream input;std::ostringstream output;abc::execute(program,input,output,cancelled);},"E_CANCELLED");
    if(failures)return 1;std::cout<<"Drawing.Point known types, copying, snapshots, narrowing, signatures and budgets passed\n";return 0;
}
