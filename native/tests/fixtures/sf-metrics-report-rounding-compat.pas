uses MetricsABC;
begin
 foreach var positives in Arr(1,3,199) do begin
  var y:=new integer[200];var p:=new integer[200];
  for var i:=0 to 199 do begin if i<positives then y[i]:=1;p[i]:=1;end;
  Writeln('rounding|',positives);Writeln(Metrics.ClassificationReport(y,p));
 end;
end.
