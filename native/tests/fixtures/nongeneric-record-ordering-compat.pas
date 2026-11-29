uses System,System.Collections.Generic;
type OrderValue=record(IComparable)
 public n:integer;
 function IComparable.CompareTo(other:Object):integer;begin if other=nil then Result:=1 else Result:=n-OrderValue(other).n;end;
 end;
 DualValue=record(IComparable<DualValue>,IComparable)
 public n:integer;
 function CompareTo(other:DualValue):integer;begin Result:=n-other.n;end;
 function IComparable.CompareTo(other:Object):integer;begin Result:=42;end;
 end;
begin
 var a,b:OrderValue;a.n:=1;b.n:=2;
 Writeln(Comparer&<OrderValue>.Default.Compare(a,b),'|',Comparer&<Object>.Default.Compare(a,b));
 var target:IComparable:=a;a.n:=99;var method:Object->integer:=target.CompareTo;target:=nil;Writeln(method(b),'|',a.n);
 a.n:=1;var values:=new List<OrderValue>;values.Add(b);values.Add(a);values.Sort;Writeln(values[0].n,'|',values[1].n);
 var ordered:=new SortedSet<OrderValue>;Writeln(ordered.Add(b),'|',ordered.Add(a),'|',ordered.Add(a),'|',ordered.Min.n,'|',ordered.Max.n);
 Writeln(Comparer&<Tuple<OrderValue>>.Default.Compare(Tuple.Create(a),Tuple.Create(b)));
 var x,y:DualValue;x.n:=1;y.n:=2;Writeln(Comparer&<DualValue>.Default.Compare(x,y),'|',Comparer&<Object>.Default.Compare(x,y));
 Writeln(Comparer&<OrderValue>.Default.GetType.Name,'|',Comparer&<DualValue>.Default.GetType.Name);
end.