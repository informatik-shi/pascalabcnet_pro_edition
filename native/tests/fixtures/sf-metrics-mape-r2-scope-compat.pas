uses MetricsABC, LinearAlgebraML;
type Holder=class
  function MAPE(a,b:Vector):real:=123;
end;
type Box=class
  Metrics:Holder;
  constructor Create;
  begin Metrics:=new Holder;end;
end;
begin
  var a:=new Vector(Arr(1.0,2.0));var b:=new Vector(Arr(2.0,2.0));
  var inferred:=Metrics.R2;Writeln(inferred(a,b).ToString('G17'));
  var Metrics:=new Holder;Writeln(Metrics.MAPE(a,b),'|',MetricsABC.Metrics.MAPE(a,b));
  var MetricsABC:=new Box;Writeln(MetricsABC.Metrics.MAPE(a,b));
end.
