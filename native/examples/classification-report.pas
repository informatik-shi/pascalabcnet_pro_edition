uses MetricsABC;
begin
  var actual:=Arr(0,0,1,1,2,2);
  var predicted:=Arr(0,1,1,1,2,0);
  Write(Metrics.ClassificationReport(actual,predicted));
end.
