uses System,System.Collections.Generic;
type S=string[3];
procedure Take(value:IComparable);begin Writeln(value.GetType.Name,'|',value.CompareTo(nil));end;
procedure Pick(value:Object);begin Writeln('object');end;
procedure Pick(value:IComparable);begin Writeln('comparable');end;
begin
 var a:IComparable:=1;Writeln(a.CompareTo(Object(2)),'|',a.GetType.Name);Take(byte(3));Take('a');Take('abc');
 Pick(1);Pick('text');var tupleValue:=Tuple.Create(1);var t:IComparable:=tupleValue;Writeln(t.CompareTo(Object(Tuple.Create(2))),'|',Object(t)=Object(tupleValue));
 var shortText:S:='abc';var shortValue:IComparable:=shortText;Writeln(shortValue.GetType.Name,'|',shortValue.CompareTo(Object('abd')));
 var n:IComparable:=nil;Writeln(n=nil);var text:string:=nil;var empty:IComparable:=text;Writeln(empty=nil);
end.