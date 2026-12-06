uses GraphWPF;

begin
  Window.SetSize(320,200);
  Pen.Width:=3;
  Pen.Color:=Colors.ForestGreen;
  var segments: array of (Point,Point):=Arr((Pnt(20,30),Pnt(140,30)),(Pnt(20,75),Pnt(140,75)));
  Lines(segments);
  GraphWPF.Lines(Arr((Pnt(180,110),Pnt(300,110)),(Pnt(180,160),Pnt(300,160))),Colors.Crimson);
  var empty: array of (Point,Point):=Arr&<(Point,Point)>;
  Lines(empty);
  Window.Save('graph-wpf-lines.png');
  Window.Close;
end.
