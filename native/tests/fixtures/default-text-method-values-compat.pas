program DefaultTextMethodValues;
uses System.Collections.Generic;
type TextFunction=()->string;
PlainValue=record public n:integer;end;
PlainClass=class public n:integer;end;
DerivedClass=class(PlainClass)
 public function ToString:string;override;begin Result:='derived';end;
end;
function MakeValue:PlainValue;
begin Write('R');Result.n:=3;end;
function MakeClass:PlainClass;
begin Write('C');Result:=new PlainClass;end;
begin
 var value:PlainValue;var first:TextFunction:=value.ToString;
 var second:TextFunction:=value.ToString;var aliasValue:=first;
 var equal:=EqualityComparer&<TextFunction>.Default;
 Writeln(first=second,'|',equal.Equals(first,second),'|',equal.Equals(first,aliasValue));
 var owner:=new PlainClass;var a:TextFunction:=owner.ToString;var b:TextFunction:=owner.ToString;
 Writeln(a=b,'|',equal.Equals(a,b),'|',a());
 var baseView:PlainClass:=new DerivedClass;var derivedView:=DerivedClass(baseView);
 var fromBase:TextFunction:=baseView.ToString;var fromDerived:TextFunction:=derivedView.ToString;
 Writeln(fromBase(),'|',fromDerived(),'|',equal.Equals(fromBase,fromDerived));
 Writeln(equal.GetHashCode(a)=equal.GetHashCode(b),'|',equal.GetHashCode(fromBase)=equal.GetHashCode(fromDerived));
 var setValues:=new HashSet<TextFunction>(Arr(first,second,a,b,fromBase,fromDerived));Writeln(setValues.Count);
 var capturedValue:TextFunction:=MakeValue().ToString;var capturedClass:TextFunction:=MakeClass().ToString;
 Writeln('|',capturedValue(),'|',capturedClass());
end.
