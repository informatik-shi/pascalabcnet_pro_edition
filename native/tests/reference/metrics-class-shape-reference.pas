uses MetricsABC, LinearAlgebraML;
begin
  var a:=new Vector(Arr(1.0,2.0,3.0));
  var b:=new Vector(Arr(2.0,2.0,1.0));
  Writeln(Metrics.MSE(a,b),'|',Metrics.RMSE(a,b),'|',Metrics.MAE(a,b));
  Writeln(MetricsABC.Metrics.MSE(a,b));
  Writeln(typeof(Metrics).IsAbstract,'|',typeof(Metrics).IsSealed,'|',typeof(Metrics).FullName);
end.
