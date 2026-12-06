uses GraphWPF;
var points:=Arr(Pnt(1,2),Pnt(3,4));
var indexCalls,deltaCalls:integer;
function Index:integer;
begin Inc(indexCalls);Write('I');Result:=0;end;
function Delta:Vector;
begin Inc(deltaCalls);Write('D');points[0]:=Pnt(10,20);Result:=Vect(1,2);end;
function Replace:Vector;
begin Inc(deltaCalls);Write('R');points:=Arr(Pnt(90,91),Pnt(92,93));Result:=Vect(2,3);end;
begin
  points[Index()]+=Delta();
  Writeln(points[0].X,'|',points[0].Y,'|',indexCalls,'|',deltaCalls);
  var original:=points;
  points[Index()]+=Replace();
  Writeln(points[0].X,'|',points[0].Y,'|',original[0].X,'|',original[0].Y,'|',indexCalls,'|',deltaCalls);
Window.Close;
end.
