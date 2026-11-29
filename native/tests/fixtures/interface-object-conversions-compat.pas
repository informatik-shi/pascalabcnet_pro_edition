uses System;
type IValue=interface function Add(value:integer):integer;end;
 Box=class(IValue,IComparable)
 public n:integer;constructor Create(value:integer);begin n:=value;end;
 function Add(value:integer):integer;begin Inc(n,value);Result:=n;end;
 function CompareTo(other:Object):integer;begin Result:=n;end;
 end;
 Counter=record(IValue,IComparable)
 public n:integer;
 function Add(value:integer):integer;begin Inc(n,value);Result:=n;end;
 function CompareTo(other:Object):integer;begin Inc(n);Result:=n;end;
 end;
begin
 var first:IValue:=new Box(5);var obj:Object:=first;var back:IValue:=IValue(obj);
 Writeln(obj.GetType.Name,'|',back.Add(2),'|',first.Add(3),'|',obj=Object(first),'|',back=first);
 var comparable:IComparable:=IComparable(obj);Writeln(comparable.CompareTo(nil));
 var valueRecord:Counter;valueRecord.n:=1;var view:IValue:=valueRecord;var boxedRecord:Object:=view;var alias:IValue:=IValue(boxedRecord);
 Writeln(alias.Add(2),'|',view.Add(3),'|',Counter(boxedRecord).n,'|',valueRecord.n,'|',view=alias);
 var snapshot:=Counter(boxedRecord);snapshot.n:=99;Writeln(Counter(boxedRecord).n,'|',snapshot.n);
 var recordComparable:IComparable:=IComparable(boxedRecord);Writeln(recordComparable.CompareTo(nil),'|',Counter(boxedRecord).n,'|',view.Add(1));
 var empty:IValue;var emptyObject:Object:=empty;Writeln(emptyObject=nil,'|',IValue(emptyObject)=nil,'|',IComparable(emptyObject)=nil);
end.