uses MetricsABC;
begin
 Writeln(Metrics.AdjustedRandIndex(new integer[0],new integer[0]).ToString('G17'));
 Writeln(Metrics.AdjustedRandIndex(Arr(9),Arr(-7)).ToString('G17'));
 Writeln(Metrics.AdjustedRandIndex(Arr(0,0,1,1),Arr(10,10,20,20)).ToString('G17'));
 Writeln(Metrics.AdjustedRandIndex(Arr(0,0,1,1),Arr(0,1,0,1)).ToString('G17'));
 Writeln(Metrics.AdjustedRandIndex(Arr(0,1,2),Arr(7,7,7)).ToString('G17'));
end.
