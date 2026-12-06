uses GraphWPF;
var current:=Pnt(1,2);
function DX:real;
begin Write('D');current.X:=10;Result:=3;end;
function DY:real;
begin Write('E');current.Y:=20;Result:=4;end;
function Left:Point;
begin Write('L');Result:=current;end;
function Right:Vector;
begin Write('R');current.X:=100;Result:=Vect(2,3);end;
begin
  current.Offset(DX(),DY());Writeln(current.X,'|',current.Y);
  var sum:=Point.Add(Left(),Right());Writeln(sum.X,'|',sum.Y,'|',current.X);
Window.Close;
end.
