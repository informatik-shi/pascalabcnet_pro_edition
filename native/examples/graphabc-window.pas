uses GraphABC;

begin
  SetWindowTitle('GraphABC | WindowCenter');
  SetWindowSize(540,360);
  ClearWindow(RGB(22,39,62));
  var origin := WindowCenter;
  SetBrushColor(RGB(248,196,93));
  FillCircle(origin.X,origin.Y,84);
  SetBrushColor(RGB(22,39,62));
  FillCircle(origin.X+32,origin.Y-21,75);
  SetPenColor(RGB(100,166,221));
  SetPenWidth(3);
  for var i := 0 to 4 do
  begin
    var y := origin.Y+100+i*14;
    Curve((0,y),(135,y-9),(270,y),(405,y-9),(539,y));
  end;
  SetBrushColor(clWhite);
  FillCircle(111,70,3);
  FillCircle(189,42,2);
  FillCircle(347,114,4);
  FillCircle(403,60,3);
  FillCircle(434,210,2);
end.
