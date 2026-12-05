uses LinearAlgebraML;
begin
  var value:=new Vector(Arr(1,2,3,4));
  var part:=value.Slice(1,2);part[0]:=9;Writeln(value,'|',part);
  Writeln(value.Head(2),'|',value.Slice(4,0),'|',value.Head(0));
  Writeln((new Vector(Arr(1.0+1e-13,-2.0-1e-13,0.0))).ToIntArray);
  var sliced:(integer,integer)->Vector:=value.Slice;var head:integer->Vector:=value.Head;
  var integers:()->array of integer:=value.ToIntArray;Writeln(sliced(2,2),'|',head(1),'|',integers());
end.
