uses PlotWPF, GraphWPF;

begin
  GraphWPF.Window.SetSize(640,480);
  var panel:=new PlotWPF.GridWPF;
  panel.Rows:=2;
  panel.Columns:=2;
  panel.InternalMargin:=8;
  for var i:=0 to 3 do
  begin
    var plot:=new LineGraphWPF(Arr(0.0,1.0,2.0),Arr(0.0,2.0,1.0),Colors.Red);
    plot.Title:='График '+i.ToString;
    plot.PlotRect:=GraphWPF.Rect(0,0,2,2);
    plot.Graph[0].Color:=Arr(Colors.Red,Colors.Blue,Colors.Green,Colors.Purple)[i];
  end;
  Writeln(panel.Rows,'|',panel.Columns,'|',panel.InternalMargin);
  GraphWPF.Window.Save('plot-grid.png');
  GraphWPF.Window.Close;
end.
