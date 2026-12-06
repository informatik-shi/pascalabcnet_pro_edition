uses PlotWPF;

begin
  var panels:=new GridWPF(2,2,8);
  var sine:=new LineGraphWPF(0,2*Pi,x -> Sin(x));
  sine.Title:='Синус';
  var cosine:=new LineGraphWPF(0,2*Pi,x -> Cos(x),Colors.Blue);
  cosine.Title:='Косинус';
  var square:=new LineGraphWPF(-2,2,x -> x*x,Colors.ForestGreen);
  square.Title:='Квадрат';
  var root:=new LineGraphWPF(0,4,x -> Sqrt(x),Colors.Purple);
  root.Title:='Квадратный корень';
end.
