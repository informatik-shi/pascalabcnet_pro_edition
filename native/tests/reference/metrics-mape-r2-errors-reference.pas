uses MetricsABC, LinearAlgebraML;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  var empty:=new Vector(0);var one:=new Vector(1);var two:=new Vector(2);
  var truth:=new Vector(Arr(0.0,real.NaN));var prediction:=new Vector(Arr(real.PositiveInfinity,0.0));
  try Metrics.MAPE(nil,nil);except on e:Exception do Writeln('mape-nil|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MAPE(one,nil);except on e:Exception do Writeln('mape-pred-nil|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MAPE(empty,one);except on e:Exception do Writeln('mape-length|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MAPE(empty,empty);except on e:Exception do Writeln('mape-empty|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MAPE(two,two);except on e:Exception do Writeln('mape-zero|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MAPE(truth,prediction);except on e:Exception do Writeln('mape-before-zero-skip|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MAPE(truth,two);except on e:Exception do Writeln('mape-true|',e.GetType.Name,'|',e.Message);end;
  try Metrics.R2(empty,empty);except on e:Exception do Writeln('r2-empty|',e.GetType.Name,'|',e.Message);end;
  try Metrics.R2(truth,prediction);except on e:Exception do Writeln('r2-two-pass|',e.GetType.Name,'|',e.Message);end;
  try Metrics.R2(two,truth);except on e:Exception do Writeln('r2-pred|',e.GetType.Name,'|',e.Message);end;
 end;
end.
