uses GraphWPF;

type PlotPoint = GraphWPF.Point;
var calls:=0;

function Sample(x,y: real): GPoint;
begin
  Inc(calls);
  Result:=Pnt(x,y);
end;

begin
  Window.SetSize(240,160);
  var origin: PlotPoint:=new GraphWPF.Point(25,28);
  var destination:=GraphWPF.Pnt(100,28);
  var copyPoint:=origin;
  copyPoint.Y:=110;
  Writeln(origin.X,'|',origin.Y,'|',copyPoint.Y,'|',GraphWPF.Pnt(2,3).Y);
  Pen.Width:=5;
  Line(origin,destination,Colors.Purple);
  FillCircle(Sample(50,74),16,Colors.Orange);
  FillEllipse(Sample(120,74),20,12,Colors.ForestGreen);
  Arc(Sample(190,113),24,0,90,Colors.Blue);
  Writeln(calls);
  Window.Save('graph-wpf-points.png');
  Window.Close;
end.
