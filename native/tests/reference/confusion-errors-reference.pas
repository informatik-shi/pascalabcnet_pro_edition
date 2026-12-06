uses MetricsABC;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  try new ConfusionMatrix(nil,nil);except on e:Exception do Writeln('nil|',e.GetType.Name,'|',e.Message);end;
  try new ConfusionMatrix(Arr(1),nil);except on e:Exception do Writeln('pred-nil|',e.GetType.Name,'|',e.Message);end;
  try new ConfusionMatrix(new integer[0],Arr(1));except on e:Exception do Writeln('length|',e.GetType.Name,'|',e.Message);end;
  try new ConfusionMatrix(new integer[0],new integer[0]);except on e:Exception do Writeln('empty|',e.GetType.Name,'|',e.Message);end;
  try new ConfusionMatrix(Arr(0,1),Arr(0,1),Arr('only'));except on e:Exception do Writeln('names|',e.GetType.Name,'|',e.Message);end;
  var cm:=new ConfusionMatrix(Arr(0,1,2),Arr(0,1,2));
  try cm.GetLabel(-1);except on e:Exception do Writeln('label-range|',e.GetType.Name,'|',e.Message);end;
  try cm.GetClassDisplayName(3);except on e:Exception do Writeln('display-range|',e.GetType.Name,'|',e.Message);end;
  try cm.GetIndex(17);except on e:Exception do Writeln('label-unknown|',e.GetType.Name,'|',e.Message);end;
  try Writeln(cm.TP);except on e:Exception do Writeln('binary|',e.GetType.Name,'|',e.Message);end;
  try cm.F1ForClass(3);except on e:Exception do Writeln('metric-range|',e.GetType.Name,'|',e.Message);end;
 end;
end.