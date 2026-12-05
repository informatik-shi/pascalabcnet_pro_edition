uses LinearAlgebraML;
var current:Vector;
function Right:Vector;
begin Write('R');current:=new Vector(Arr(9,9));Result:=new Vector(Arr(2,3));end;
begin
  current:=new Vector(Arr(1,1));var old:=current;current+=Right;
  Writeln('|',current,'|',old,'|',Object(current)=Object(old));
end.
