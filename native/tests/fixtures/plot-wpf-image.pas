uses PlotWPF, GraphWPF;

begin
  GraphWPF.Window.SetSize(480,320);
  var chart:=new LineGraphWPF(Arr(0.0,1.0,2.0,3.0,4.0),Arr(0.0,3.0,1.0,4.0,2.0),Colors.Red);
  chart.Title:='Линейный график';
  chart.PlotRect:=GraphWPF.Rect(0,0,4,4);
  chart.AddLineGraph(Arr(0.0,1.0,2.0,3.0,4.0),Arr(4.0,1.0,3.0,0.0,2.0),Colors.Blue);
  Writeln(chart.Title,'|',chart.PlotRect.Width,'|',chart.PlotRect.Height);
  GraphWPF.Window.Save('plot-reference.png');
  GraphWPF.Window.Close;
end.
