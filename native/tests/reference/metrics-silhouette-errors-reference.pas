uses MetricsABC,LinearAlgebraML;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  var empty:=new Matrix(0,1);var x:=new Matrix(3,1);x[0,0]:=real.NaN;x[1,0]:=real.PositiveInfinity;
  try Metrics.SilhouetteSamples(nil,nil);except on e:Exception do Writeln('nil|',e.GetType.Name,'|',e.Message);end;
  try Metrics.SilhouetteSamples(empty,nil);except on e:Exception do Writeln('labels-nil|',e.GetType.Name,'|',e.Message);end;
  try Metrics.SilhouetteSamples(empty,Arr(0));except on e:Exception do Writeln('empty|',e.GetType.Name,'|',e.Message);end;
  try Metrics.SilhouetteScore(empty,Arr(0));except on e:Exception do Writeln('score-empty|',e.GetType.Name,'|',e.Message);end;
  try Metrics.SilhouetteSamples(x,Arr(0));except on e:Exception do Writeln('length|',e.GetType.Name,'|',e.Message);end;
  try Metrics.SilhouetteSamples(x,Arr(0,0,0));except on e:Exception do Writeln('clusters|',e.GetType.Name,'|',e.Message);end;
  try Metrics.SilhouetteSamples(x,Arr(0,1,2));except on e:Exception do Writeln('finite-i|',e.GetType.Name,'|',e.Message);end;
  x[0,0]:=0;
  try Metrics.SilhouetteSamples(x,Arr(0,0,1));except on e:Exception do Writeln('finite-t|',e.GetType.Name,'|',e.Message);end;
  var bad:=new Matrix(3,2);bad[0,1]:=real.NaN;bad[1,0]:=real.PositiveInfinity;
  try Metrics.SilhouetteSamples(bad,Arr(0,0,1));except on e:Exception do Writeln('finite-pair-order|',e.GetType.Name,'|',e.Message);end;
 end;
end.
