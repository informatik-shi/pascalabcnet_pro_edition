uses PlotWPF;

begin
  var x:=Arr(1.0,2.0,3.0,4.0,5.0);
  var chart:=new MarkerGraphWPF(x,Arr(5.0,15.0,7.0,12.0,2.0),Colors.Crimson,MarkerType.Diamond,12);
  chart.AddLineGraph(x,Arr(5.0,15.0,7.0,12.0,2.0),Colors.SteelBlue);
  chart.AddMarkerGraph(x,Arr(3.0,7.0,6.0,11.0,1.0),Colors.ForestGreen,MarkerType.Box,8);
  chart.Title:='Измерения';
  chart.PlotRect:=Rect(0,0,6,16);
end.
