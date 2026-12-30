uses GraphABC;

begin
  Window.Title := 'GraphABC | Window.Center';
  Window.SetSize(540,360);
  Window.Clear(RGB(22,39,62));
  var origin := Window.Center;
  Brush.Color := RGB(248,196,93);
  FillCircle(origin.X,origin.Y,84);
  Brush.Color := RGB(22,39,62);
  FillCircle(origin.X+32,origin.Y-21,75);
  Pen.Color := RGB(100,166,221);
  Pen.Width := 3;
  for var i := 0 to 4 do
  begin
    var y := origin.Y+100+i*14;
    Curve((0,y),(135,y-9),(270,y),(405,y-9),(539,y));
  end;
  Brush.Color := clWhite;
  FillCircle(111,70,3);
  FillCircle(189,42,2);
  FillCircle(347,114,4);
  FillCircle(403,60,3);
  FillCircle(434,210,2);
end.
