uses MetricsABC;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  var empty:=new integer[0];var one:=Arr(1);
  try Metrics.ClassificationReport(nil,nil);except on e:Exception do Writeln('nil|',e.GetType.Name,'|',e.Message);end;
  try Metrics.ClassificationReport(one,nil);except on e:Exception do Writeln('pred-nil|',e.GetType.Name,'|',e.Message);end;
  try Metrics.ClassificationReport(empty,one);except on e:Exception do Writeln('length|',e.GetType.Name,'|',e.Message);end;
  try Metrics.ClassificationReport(empty,empty);except on e:Exception do Writeln('empty|',e.GetType.Name,'|',e.Message);end;
 end;
end.
