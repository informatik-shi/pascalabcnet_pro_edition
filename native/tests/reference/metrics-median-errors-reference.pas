uses MetricsABC, LinearAlgebraML;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  var empty:=new Vector(0);var one:=new Vector(1);var two:=new Vector(2);var truth:=new Vector(Arr(0.0,real.NaN));var prediction:=new Vector(Arr(real.PositiveInfinity,0.0));
  try Metrics.MedianAE(nil,nil);except on e:Exception do Writeln('nil-both|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MedianAE(one,nil);except on e:Exception do Writeln('nil-pred|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MedianAE(empty,one);except on e:Exception do Writeln('length|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MedianAE(empty,empty);except on e:Exception do Writeln('empty|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MedianAE(truth,prediction);except on e:Exception do Writeln('row-order|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MedianAE(truth,two);except on e:Exception do Writeln('true|',e.GetType.Name,'|',e.Message);end;
  try Metrics.MedianAE(two,truth);except on e:Exception do Writeln('pred|',e.GetType.Name,'|',e.Message);end;
 end;
end.
