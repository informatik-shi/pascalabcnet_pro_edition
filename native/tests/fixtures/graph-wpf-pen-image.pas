uses GraphWPF;
begin
  Window.SetSize(240,160);
  GraphWPF.Pen.Color:=GraphWPF.Colors.Purple;
  Pen.Width:=5;
  Pen.RoundCap:=True;
  Brush.Color:=Colors.Gold;
  MoveTo(30,40);
  LineTo(95,40);
  LineBy(0,30);
  MoveBy(25,0);
  LineRel(0,-30);
  Writeln(Pen.X,'|',Pen.Y,'|',Pen.Width,'|',Pen.RoundCap);
  Writeln(GraphWPF.Pen.Color.R,'|',GraphWPF.Colors.Gold.R);
  Rectangle(145,26,60,55);
  Window.Save('graph-wpf.png');
  Window.Close;
end.
