uses MetricsABC, LinearAlgebraML;
type Holder=class
  function MSE(a,b:Vector):real:=123;
end;
type Box=class
  Metrics:Holder;
  constructor Create;
  begin Metrics:=new Holder;end;
end;
begin
  var a:=new Vector(Arr(1.0,2.0));var b:=new Vector(Arr(2.0,2.0));
  var inferred:=Metrics.RMSE;Writeln(inferred(a,b).ToString('G17'));
  var Metrics:=new Holder;Writeln(Metrics.MSE(a,b),'|',MetricsABC.Metrics.MSE(a,b));
  var MetricsABC:=new Box;Writeln(MetricsABC.Metrics.MSE(a,b));
end.
