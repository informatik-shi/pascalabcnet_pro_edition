uses MetricsABC, LinearAlgebraML;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  var empty:=new Vector(0);var one:=new Vector(1);var two:=new Vector(2);
  var nan:=new Vector(Arr(0.0,real.NaN));var badPred:=new Vector(Arr(real.PositiveInfinity,0.0));
  try Metrics.MSE(nil,nil);except on e:Exception do Writeln('nil-both|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MSE(one,nil);except on e:Exception do Writeln('nil-pred|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MSE(empty,one);except on e:Exception do Writeln('length|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MSE(empty,empty);except on e:Exception do Writeln('empty-mse|',e.GetType.Name,'|',e.Message);end;
  try Metrics.RMSE(empty,empty);except on e:Exception do Writeln('empty-rmse|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MAE(empty,empty);except on e:Exception do Writeln('empty-mae|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MSE(nan,badPred);except on e:Exception do Writeln('row-order|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MSE(nan,two);except on e:Exception do Writeln('mse-true|',e.GetType.Name,'|',e.Message);end;
  try Metrics.RMSE(two,nan);except on e:Exception do Writeln('rmse-pred|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MAE(nan,two);except on e:Exception do Writeln('mae-true|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MAE(two,nan);except on e:Exception do Writeln('mae-pred|',e.GetType.Name,'|',e.Message);end;
 end;
end.
