uses PlotWPF;

begin
  var chart:=new LineGraphWPF(0,Pi,x -> Sin(x));
  chart.Title:='Косинус';
  chart.PlotRect:=Rect(0,-1.2,Pi,2.4);
  var curve:=chart.Graph[0];
  curve.ChangeData(0,Pi,x -> Cos(x));
  curve.Color:=Colors.ForestGreen;
  curve.Thickness:=3;
end.
