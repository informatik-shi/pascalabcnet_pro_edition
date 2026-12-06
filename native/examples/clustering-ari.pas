uses MetricsABC;
begin
  var actual:=Arr(0,0,1,1);
  var samePartition:=Arr(10,10,20,20);
  var crossed:=Arr(0,1,0,1);
  Writeln(Metrics.AdjustedRandIndex(actual,samePartition).ToString('G17'));
  Writeln(Metrics.AdjustedRandIndex(actual,crossed).ToString('G17'));
end.
