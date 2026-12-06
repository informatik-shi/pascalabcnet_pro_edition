uses GraphWPF;

begin
  Window.SetSize(320,200);
  Pen.Width:=2;
  SetMathematicCoords(-4,4,false);
  Writeln(XMin,'|',XMax,'|',YMin,'|',YMax,'|',Round(Pen.Width*100));
  Line(-3,-1,3,1,Colors.Crimson);
  FillCircle(1,1,0.4,Colors.ForestGreen);
  FillRectangle(-3,-1,1,1,Colors.CornflowerBlue);
  TextOut(-1.5,1.3,'Верх',Colors.Purple);
  Arc(2.5,-1,0.6,0,90,Colors.DarkOrange);
  Window.Save('graph-wpf-coordinates-math.png');
  SetStandardCoords(2,20,15);
  Writeln(XMin,'|',XMax,'|',YMin,'|',YMax,'|',Pen.Width);
  FillRectangle(15,10,20,25,Colors.CornflowerBlue);
  Line(0,0,45,20,Colors.Crimson);
  Window.Save('graph-wpf-coordinates-standard.png');
  GraphWPF.SetMathematicCoords(-4,4,-3);
  Writeln(GraphWPF.XMin,'|',GraphWPF.XMax,'|',GraphWPF.YMin,'|',GraphWPF.YMax,'|',Round(Pen.Width*100));
  Window.Save('graph-wpf-coordinates-grid.png');
  Window.Close;
end.
