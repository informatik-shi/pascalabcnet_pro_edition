uses LinearAlgebraML;
begin
  var integers:array of integer;var reals:array of real;
  try var value:Vector:=integers;except on e:System.Exception do Writeln(e.GetType.Name);end;
  try Writeln(Vector(reals));except on e:System.Exception do Writeln(e.GetType.Name);end;
end.
