uses System,System.Collections.Generic;
type Plain=class end;
 Fallback=record(IComparable)
 public n:integer;function CompareTo(other:Object):integer;begin Inc(n);Result:=n;end;
 end;
 Counted=record(IComparable)
 public n:integer;
 function CompareTo(other:Object):integer;
 begin Inc(n);if other=nil then Result:=100+n else Result:=n-Counted(other).n;end;
 end;
begin
 var a,b:Counted;a.n:=1;b.n:=4;
 Writeln(Comparer&<Counted>.Default.Compare(a,b),'|',a.n,'|',b.n);
 var i:IComparable:=a;Writeln(i.CompareTo(b),'|',i.CompareTo(b),'|',a.n);
 var x:Object:=a;var y:Object:=b;Writeln(Comparer&<Object>.Default.Compare(x,y),'|',Comparer&<Object>.Default.Compare(x,y),'|',Counted(x).n,'|',a.n);
 Writeln(Comparer&<Object>.Default.Compare(x,x));
 Writeln(Comparer&<Counted>.Default.Compare(a,a),'|',a.n);
 var method:Object->integer:=i.CompareTo;Writeln(method(nil),'|',i.CompareTo(nil));
 Writeln(Comparer&<Counted>.Default.GetType.Name);
 var j:IComparable:=b;var k:IComparable:=a;
 Writeln(Comparer&<IComparable>.Default.Compare(k,j),'|',Comparer&<IComparable>.Default.Compare(k,j),'|',Comparer&<IComparable>.Default.Compare(k,k),'|',k.CompareTo(nil));
 Writeln(Comparer&<IComparable>.Default.Compare(nil,k),'|',Comparer&<IComparable>.Default.Compare(k,nil));
 var fallbackValue:Fallback;fallbackValue.n:=5;var boxedFallback:Object:=fallbackValue;var plainValue:Object:=new Plain;
 Writeln(Comparer&<Object>.Default.Compare(plainValue,boxedFallback),'|',Comparer&<Object>.Default.Compare(plainValue,boxedFallback),'|',Fallback(boxedFallback).n,'|',fallbackValue.n);
end.