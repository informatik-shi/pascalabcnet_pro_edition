uses MetricsABC;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  var empty:=new integer[0];var one:=Arr(1);
  try Metrics.Precision(nil,nil,avMacro);except on e:Exception do Writeln('precision-nil|',e.GetType.Name,'|',e.Message);end;
  try Metrics.Recall(one,nil,avMicro);except on e:Exception do Writeln('recall-pred-nil|',e.GetType.Name,'|',e.Message);end;
  try Metrics.F1(empty,one,avWeighted);except on e:Exception do Writeln('f1-length|',e.GetType.Name,'|',e.Message);end;
  try Metrics.Precision(empty,empty,avMacro);except on e:Exception do Writeln('precision-empty|',e.GetType.Name,'|',e.Message);end;
  try Metrics.Recall(empty,empty,avMicro);except on e:Exception do Writeln('recall-empty|',e.GetType.Name,'|',e.Message);end;
  try Metrics.F1(empty,empty,Averaging(42));except on e:Exception do Writeln('invalid-mode-empty|',e.GetType.Name,'|',e.Message);end;
 end;
end.