uses LinearAlgebraML,System.Collections.Generic;
type Range=(integer,integer)->Vector;
begin
  var value:=new Vector(Arr(1,2,3));
  var first:Range:=value.Slice;var second:Range:=value.Slice;
  Writeln(first=second,'|',EqualityComparer&<Range>.Default.Equals(first,second));
  var emptyA:=value.Slice(0,0);var emptyB:=value.Slice(3,0);
  Writeln(Object(emptyA)<>Object(emptyB),'|',Object(emptyA.Data)<>Object(emptyB.Data));
  var copied:=value.ToIntArray;copied[0]:=99;Writeln(value,'|',copied);
  value[0]:=7;Writeln(first(0,1),'|',value.Head(3));
  Writeln((new Vector(0)).ToIntArray.Length,'|',(new Vector(Arr(-2147483648.0,2147483647.0))).ToIntArray);
end.
