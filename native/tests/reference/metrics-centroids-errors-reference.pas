uses MetricsABC,LinearAlgebraML;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  var empty:=new Matrix(0,1);var bad:=new Matrix(3,1);bad[0,0]:=real.NaN;
  try Metrics.CalinskiHarabaszScore(nil,nil);except on e:Exception do Writeln('ch-nil|',e.GetType.Name,'|',e.Message);end;
  try Metrics.DaviesBouldinScore(empty,nil);except on e:Exception do Writeln('db-labels-nil|',e.GetType.Name,'|',e.Message);end;
  try Metrics.CalinskiHarabaszScore(empty,Arr(0));except on e:Exception do Writeln('ch-empty|',e.GetType.Name,'|',e.Message);end;
  try Metrics.DaviesBouldinScore(empty,Arr(0));except on e:Exception do Writeln('db-length-empty|',e.GetType.Name,'|',e.Message);end;
  try Metrics.DaviesBouldinScore(empty,new integer[0]);except on e:Exception do Writeln('db-empty|',e.GetType.Name,'|',e.Message);end;
  try Metrics.CalinskiHarabaszScore(bad,Arr(0));except on e:Exception do Writeln('ch-length|',e.GetType.Name,'|',e.Message);end;
  try Metrics.CalinskiHarabaszScore(bad,Arr(0,0,0));except on e:Exception do Writeln('ch-clusters|',e.GetType.Name,'|',e.Message);end;
  try Metrics.CalinskiHarabaszScore(bad,Arr(0,1,2));except on e:Exception do Writeln('ch-n-k|',e.GetType.Name,'|',e.Message);end;
  try Metrics.CalinskiHarabaszScore(bad,Arr(0,0,1));except on e:Exception do Writeln('ch-finite|',e.GetType.Name,'|',e.Message);end;
  try Metrics.DaviesBouldinScore(bad,Arr(0,0,0));except on e:Exception do Writeln('db-finite-before-clusters|',e.GetType.Name,'|',e.Message);end;
  var huge:=new Matrix(4,1);for var i:=0 to 3 do huge[i,0]:=real.MaxValue;
  try Metrics.CalinskiHarabaszScore(huge,Arr(0,0,1,1));except on e:Exception do Writeln('ch-result|',e.GetType.Name,'|',e.Message);end;
 end;
end.
