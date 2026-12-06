uses PlotWPF, GraphWPF;

begin
  GraphWPF.Window.SetSize(480,320);
  var chart:=new MarkerGraphWPF(Arr(1.0,2.0,3.0),Arr(1.0,2.0,3.0),Colors.Red,MarkerType.Circle,10);
  var base: PlotWPF.BaseGraphWPF:=chart;
  base.Title:='Маркеры';
  base.PlotRect:=GraphWPF.Rect(0,0,4,4);
  base.AddMarkerGraph(Arr(1.0,2.0,3.0),Arr(3.0,1.0,2.0),Colors.Blue,MarkerType.Diamond,14);
  base.AddMarkerGraph(Arr(1.0),Arr(2.0),Colors.Green,PlotWPF.MarkerType.Box,12);
  base.AddMarkerGraph(Arr(2.0),Arr(3.0),Colors.Purple,MarkerTyp.Triangle,12);
  base.AddMarkerGraph(Arr(3.0),Arr(1.0),Colors.Orange,MarkerType.Cross,12);
  Writeln(base.Title,'|',Ord(MarkerType.Diamond));
  GraphWPF.Window.Save('plot-markers.png');
  GraphWPF.Window.Close;
end.
