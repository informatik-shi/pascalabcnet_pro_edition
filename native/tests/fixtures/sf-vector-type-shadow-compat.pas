uses LinearAlgebraML;
type Vector=integer;
begin
  var count:Vector:=7;var actual:=new LinearAlgebraML.Vector(Arr(2,3));
  Writeln(count,'|',actual.Length,'|',actual[1]);
end.
