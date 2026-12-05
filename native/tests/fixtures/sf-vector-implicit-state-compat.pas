uses LinearAlgebraML;
var hits:integer;
function MakeValues:array of integer;
begin Inc(hits);Result:=Arr(hits,2);end;
function Echo(value:Vector):Vector:=value;
begin
  var v:Vector:=MakeValues;Writeln(hits,'|',v);
  Writeln(Echo(MakeValues),'|',hits);
  Writeln(LinearAlgebraML.Vector(MakeValues).Length,'|',hits);
end.
