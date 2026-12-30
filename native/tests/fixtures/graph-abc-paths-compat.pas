uses GraphABC;

var calls := 0;
function Corners(x: integer): array of Point;
begin
  Inc(calls);
  Result := Arr(Pnt(x,10), Pnt(x+30,10), Pnt(x+30,40), Pnt(x,40));
end;

begin
  ClearWindow(clWhite);
  SetSmoothingOff;
  SetPenColor(clBlue);
  SetBrushColor(clRed);
  MoveTo(211,99);
  Polyline(Corners(10));
  DrawPolygon((60,10),(90,10),(90,40),(60,40));
  var coords := Arr((110,10),(140,10),(140,40),(110,40));
  FillPolygon(coords);
  GraphABC.Polygon(Corners(160));
  var pts := Corners(210);
  var draw: procedure(a: array of Point) := DrawPolygon;
  draw(pts);
  pts[0] := Pnt(200,20);
  Polygon((10,60),(50,100),(10,100),(50,60));
  SaveWindow('graphabc-paths.png');
  Writeln(calls,'|',PenX,'|',PenY,'|',PenColor.ToString,'|',BrushColor.ToString);
  CloseWindow;
end.
