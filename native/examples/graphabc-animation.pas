uses GraphABC;

begin
  Window.Title := 'GraphABC | Orbit';
  Window.SetSize(520,360);
  Window.CenterOnScreen;
  var p := Window.Center;
  var sky := RGB(14,24,46);
  var sun := RGB(252,193,74);
  var orbit := RGB(53,91,127);
  var planet := RGB(118,218,221);
  LockDrawing;
  for var i := 0 to 180 do
  begin
    Window.Clear(sky);
    Pen.Color := orbit;
    Pen.Width := 2;
    DrawEllipse(60,70,460,290);
    Brush.Color := sun;
    FillCircle(p.X,p.Y,36);
    var angle := i*Pi/90;
    var x := p.X + Round(200*Cos(angle));
    var y := p.Y + Round(110*Sin(angle));
    Brush.Color := planet;
    FillCircle(x,y,15);
    Brush.Color := clWhite;
    FillCircle(x-4,y-5,3);
    Redraw;
    Sleep(20);
  end;
  UnlockDrawing;
end.
