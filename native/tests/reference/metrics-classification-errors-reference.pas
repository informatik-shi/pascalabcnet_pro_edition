uses MetricsABC;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  var empty:=new integer[0];var one:=Arr(1);var two:=Arr(0,1);
  try Metrics.Accuracy(nil,nil);except on e:Exception do Writeln('accuracy-nil|',e.GetType.Name,'|',e.Message);end;
  try Metrics.Accuracy(one,nil);except on e:Exception do Writeln('accuracy-pred-nil|',e.GetType.Name,'|',e.Message);end;
  try Metrics.Accuracy(empty,one);except on e:Exception do Writeln('accuracy-length|',e.GetType.Name,'|',e.Message);end;
  try Metrics.Accuracy(empty,empty);except on e:Exception do Writeln('accuracy-empty|',e.GetType.Name,'|',e.Message);end;
  try Metrics.Precision(empty,empty);except on e:Exception do Writeln('precision-empty|',e.GetType.Name,'|',e.Message);end;
  try Metrics.Recall(one,one);except on e:Exception do Writeln('recall-one-class|',e.GetType.Name,'|',e.Message);end;
  try Metrics.F1(Arr(0,1,2),Arr(0,1,2));except on e:Exception do Writeln('f1-three-class|',e.GetType.Name,'|',e.Message);end;
  try Metrics.Specificity(one,nil);except on e:Exception do Writeln('specificity-nil|',e.GetType.Name,'|',e.Message);end;
  try Metrics.BalancedAccuracy(empty,one);except on e:Exception do Writeln('balanced-length|',e.GetType.Name,'|',e.Message);end;
  try Metrics.BalancedAccuracy(empty,empty);except on e:Exception do Writeln('balanced-empty|',e.GetType.Name,'|',e.Message);end;
 end;
end.