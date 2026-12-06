uses GraphWPF;
begin
  Window.SetSize(240,160);
  Pen.Width:=6;
  Pen.Color:=Colors.Purple;
  Brush.Color:=Colors.Gold;
  Arc(48,55,25,90,0,Colors.Blue);
  FillSector(123,55,25,0,90,Colors.LimeGreen);
  DrawSector(191,55,25,180,270);
  Pie(54,116,24,90,180);
  FillSector(125,115,23,45,450,Colors.Red);
  Sector(191,115,24,0,45,Colors.SkyBlue);
  Window.Save('graph-wpf-arcs.png');
  Window.Close;
end.
