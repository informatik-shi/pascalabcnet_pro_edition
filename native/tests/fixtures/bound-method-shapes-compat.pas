program BoundMethodShapes;
uses System.Collections.Generic;
type Mutator=procedure(var value:integer);
Reducer=function(params values:array of integer):integer;
IEdit=interface
 procedure Change(var value:integer);
 function Sum(params values:array of integer):integer;
end;
OwnerValue=class(IEdit)
 public hits:integer;
 procedure Change(var value:integer);begin hits+=1;value+=2;end;
 function Sum(params values:array of integer):integer;begin hits+=1;Result:=values.Sum;end;
 function OtherSum(params values:array of integer):integer;begin hits+=1;Result:=values.Sum;end;
end;
begin
 var owner:=new OwnerValue;var view:IEdit:=owner;
 var a:Mutator:=owner.Change;var b:Mutator:=owner.Change;var c:Mutator:=view.Change;
 var editEq:=EqualityComparer&<Mutator>.Default;
 Writeln(editEq.Equals(a,b),'|',editEq.Equals(a,c),'|',editEq.GetHashCode(a)=editEq.GetHashCode(c),'|',owner.hits);
 var n:=1;a(n);c(n);Writeln(n,'|',owner.hits);
 var d:Reducer:=owner.Sum;var e:Reducer:=view.Sum;var f:Reducer:=owner.OtherSum;
 var reducedComparer:IEqualityComparer<Reducer>:=EqualityComparer&<Reducer>.Default;
 Writeln(reducedComparer.Equals(d,e),'|',reducedComparer.Equals(d,f),'|',reducedComparer.GetHashCode(d)=reducedComparer.GetHashCode(e),'|',owner.hits);
 Writeln(d(Arr(1,2)),'|',e(Arr(3,4)),'|',owner.hits);
end.
