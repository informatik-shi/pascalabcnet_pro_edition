uses MetricsABC, LinearAlgebraML;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  var empty:=new Vector(0);var one:=new Vector(1);var two:=new Vector(2);var truth:=new Vector(Arr(0.5,real.NaN));var prediction:=new Vector(Arr(real.PositiveInfinity,0.0));
  try Metrics.LogLoss(nil,nil);except on e:Exception do Writeln('nil-both|',e.GetType.Name,'|',e.Message);end;
  try Metrics.LogLoss(one,nil);except on e:Exception do Writeln('nil-pred|',e.GetType.Name,'|',e.Message);end;
  try Metrics.LogLoss(empty,one);except on e:Exception do Writeln('length|',e.GetType.Name,'|',e.Message);end;
  try Metrics.LogLoss(empty,empty);except on e:Exception do Writeln('empty|',e.GetType.Name,'|',e.Message);end;
  try Metrics.LogLoss(truth,prediction);except on e:Exception do Writeln('finite-before-label|',e.GetType.Name,'|',e.Message);end;
  try Metrics.LogLoss(truth,two);except on e:Exception do Writeln('label|',e.GetType.Name,'|',e.Message);end;
  try Metrics.LogLoss(Arr(0.5),Arr(-0.2));except on e:Exception do Writeln('label-before-probability|',e.GetType.Name,'|',e.Message);end;
  try Metrics.LogLoss(Arr(0.0),Arr(-0.2));except on e:Exception do Writeln('negative-probability|',e.GetType.Name,'|',e.Message);end;
  try Metrics.LogLoss(Arr(1.0),Arr(1.2));except on e:Exception do Writeln('large-probability|',e.GetType.Name,'|',e.Message);end;
 end;
end.
