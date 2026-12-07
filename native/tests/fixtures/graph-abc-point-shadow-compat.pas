uses GraphABC;
type Point=record z:integer;end;
function Pnt:string:='user';
begin
  var local:Point;local.z:=17;
  Writeln(local.z,'|',Pnt(),'|',GraphABC.Pnt(1,2).ToString);
end.
