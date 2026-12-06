uses GraphWPF;

var pointCalls:=0;

function Points(x,y: real): array of Point;
begin
  Inc(pointCalls);
  Result:=Arr(Pnt(x,y),Pnt(x+45,y),Pnt(x+25,y+40));
end;

begin
  Window.SetSize(240,160);
  Pen.Width:=5;
  Pen.Color:=Colors.Purple;
  Brush.Color:=Colors.Gold;
  PolyLine(Points(20,35),Colors.Blue);
  Polygon(Points(95,35));
  DrawPolygon(Points(170,35),Colors.Red);
  FillPolygon(Points(20,95),Colors.ForestGreen);
  Polygon(Points(95,95),Colors.SkyBlue);
  FillPolygon(Arr(Pnt(170,95),Pnt(216,135),Pnt(170,135),Pnt(216,95)),Colors.Orange);
  Writeln(pointCalls);
  Window.Save('graph-wpf-polygons.png');
  Window.Close;
end.
