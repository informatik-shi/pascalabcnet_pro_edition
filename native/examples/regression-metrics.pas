uses MetricsABC, LinearAlgebraML;
begin
 var actual:=new Vector(Arr(1.0,2.0,3.0,4.0));
 var predicted:=new Vector(Arr(2.0,2.0,1.0,5.0));
 Writeln('MSE: ',Metrics.MSE(actual,predicted).ToString('G17'));
 Writeln('RMSE: ',Metrics.RMSE(actual,predicted).ToString('G17'));
 Writeln('MAE: ',Metrics.MAE(actual,predicted).ToString('G17'));
 Writeln('MAPE: ',Metrics.MAPE(actual,predicted).ToString('G17'));
 Writeln('R2: ',Metrics.R2(actual,predicted).ToString('G17'));
 Writeln('MedianAE: ',Metrics.MedianAE(actual,predicted).ToString('G17'));
end.
