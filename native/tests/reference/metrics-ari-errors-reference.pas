uses MetricsABC;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  try Metrics.AdjustedRandIndex(nil,nil);except on e:Exception do Writeln('nil|',e.GetType.Name,'|',e.Message);end;
  try Metrics.AdjustedRandIndex(new integer[0],nil);except on e:Exception do Writeln('pred-nil|',e.GetType.Name,'|',e.Message);end;
  try Metrics.AdjustedRandIndex(new integer[0],Arr(1));except on e:Exception do Writeln('length|',e.GetType.Name,'|',e.Message);end;
 end;
end.
