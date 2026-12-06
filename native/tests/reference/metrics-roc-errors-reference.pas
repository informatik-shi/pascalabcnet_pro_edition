uses MetricsABC, LinearAlgebraML;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  var empty:=new Vector(0);var one:=new Vector(1);var two:=new Vector(2);
  try Metrics.ROC(nil,nil);except on e:Exception do Writeln('roc-nil|',e.GetType.Name,'|',e.Message);end;
  try Metrics.ROC(one,nil);except on e:Exception do Writeln('roc-pred-nil|',e.GetType.Name,'|',e.Message);end;
  try Metrics.ROC(empty,one);except on e:Exception do Writeln('roc-length|',e.GetType.Name,'|',e.Message);end;
  try Metrics.ROC(empty,empty);except on e:Exception do Writeln('roc-empty|',e.GetType.Name,'|',e.Message);end;
  try Metrics.AUC(empty,empty);except on e:Exception do Writeln('auc-empty|',e.GetType.Name,'|',e.Message);end;
  try Metrics.ROC(two,two);except on e:Exception do Writeln('roc-one-class|',e.GetType.Name,'|',e.Message);end;
  try Metrics.AUC(two,two);except on e:Exception do Writeln('auc-one-class|',e.GetType.Name,'|',e.Message);end;
  try Metrics.ROC(Arr(0.5,real.NaN),Arr(real.PositiveInfinity,0.0));except on e:Exception do Writeln('finite-before-label|',e.GetType.Name,'|',e.Message);end;
  try Metrics.ROC(Arr(0.5,1.0),Arr(-0.2,0.0));except on e:Exception do Writeln('label-before-probability|',e.GetType.Name,'|',e.Message);end;
  try Metrics.AUC(Arr(0.0,1.0),Arr(-0.2,0.0));except on e:Exception do Writeln('auc-probability|',e.GetType.Name,'|',e.Message);end;
 end;
end.
