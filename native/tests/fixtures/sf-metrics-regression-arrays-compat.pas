uses MetricsABC;
begin
 Writeln(Metrics.MSE(Arr(1.0,2.0),Arr(2.0,2.0)),'|',Metrics.RMSE(Arr(1.0,2.0),Arr(2.0,2.0)),'|',Metrics.MAE(Arr(1.0,2.0),Arr(2.0,2.0)));
 Writeln(MetricsABC.Metrics.MSE(Arr(1,2),Arr(2,2)));
end.
