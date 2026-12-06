uses PlotWPF, GraphWPF;

begin
  GraphWPF.Window.SetSize(480,320);
  var x:=Arr(0.0,1.0,2.0,3.0,4.0);
  var chart:=new LineGraphWPF(x,Arr(0.0,1.0,2.0,3.0,4.0),Colors.Red);
  chart.Title:='Изменение данных';
  chart.PlotRect:=GraphWPF.Rect(0,0,4,4);
  chart.AddMarkerGraph(Arr(1.0,3.0),Arr(1.0,3.0),Colors.Blue,MarkerType.Circle,10);
  GraphWPF.Window.Save('plot-series-before.png');
  var line: PlotWPF.ChartGr:=chart.Graph[0];
  var marks:=chart.Graph[1];
  Writeln(line.Color.R,'|',marks.Color.B);
  line.ChangeData(0,4,v -> 4-v);
  line.Color:=Colors.ForestGreen;
  line.Thickness:=3;
  marks.ChangeData(Arr(1.0,3.0),Arr(2.0,2.0));
  marks.MarkerType:=MarkerType.Diamond;
  marks.Color:=Colors.Purple;
  Writeln(chart.Graph[0].Color.G,'|',chart.Graph[1].Color.B);
  GraphWPF.Window.Save('plot-series-after.png');
  GraphWPF.Window.Close;
end.
