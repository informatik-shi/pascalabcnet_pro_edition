uses MetricsABC, LinearAlgebraML;
type Holder=class
  function LogLoss(a,b:Vector):real:=123;
end;
type Box=class
  Metrics:Holder;
  constructor Create;
  begin Metrics:=new Holder;end;
end;
begin
  var a:=new Vector(Arr(0.0,1.0));var b:=new Vector(Arr(0.2,0.8));
  var inferred:=Metrics.LogLoss;Writeln(inferred(a,b).ToString('G17'));
  var Metrics:=new Holder;Writeln(Metrics.LogLoss(a,b),'|',MetricsABC.Metrics.LogLoss(a,b));
  var MetricsABC:=new Box;Writeln(MetricsABC.Metrics.LogLoss(a,b));
end.
