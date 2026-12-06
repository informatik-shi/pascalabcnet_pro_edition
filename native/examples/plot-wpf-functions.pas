uses PlotWPF;

begin
  var chart:=new LineGraphWPF(0,2*Pi,x -> Sin(x));
  chart.AddLineGraph(0,2*Pi,x -> Cos(x),Colors.Blue);
  chart.Title:='Синус и косинус';
  chart.PlotRect:=Rect(0,-1.2,2*Pi,2.4);
end.
