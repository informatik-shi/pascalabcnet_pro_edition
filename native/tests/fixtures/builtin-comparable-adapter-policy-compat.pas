uses System,System.Collections.Generic;
type Counter=record(IComparable)
 public n:integer;
 function CompareTo(other:Object):integer;begin Inc(n);Result:=n-Counter(other).n;end;
 end;
begin
 var value:Counter;value.n:=1;var tupleValue:=Tuple.Create(value);var obj:Object:=tupleValue;var comparable:IComparable:=IComparable(obj);
 Writeln('direct|',comparable.CompareTo(obj),'|',value.n,'|',tupleValue.Item1.n);
 Writeln('default|',Comparer&<Object>.Default.Compare(obj,obj),'|',Comparer&<IComparable>.Default.Compare(comparable,comparable));
end.