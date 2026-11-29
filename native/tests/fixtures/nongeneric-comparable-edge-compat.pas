uses System,System.Collections.Generic;
type Plain=class end;
 MinValue=class(IComparable)
 public function CompareTo(other:Object):integer;begin Result:=integer.MinValue;end;
 end;
 Other=class(IComparable)
 public function IComparable.CompareTo(other:Object):integer;begin Result:=31;end;
 end;
begin
 var a:=new MinValue;var b:=new Plain;var x:=new Other;
 Writeln(Comparer&<Object>.Default.Compare(b,a));
 Writeln(Comparer&<Object>.Default.Compare(x,1));
 var target:IComparable:=x;var compare:Object->integer:=target.CompareTo;Writeln(compare(b));
 Writeln(typeof(IComparable).Name,'|',typeof(IComparable).Namespace,'|',typeof(IComparable).AssemblyQualifiedName);
end.