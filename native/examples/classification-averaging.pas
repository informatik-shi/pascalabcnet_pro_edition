uses MetricsABC;
begin
 var actual:=Arr(-7,-7,42,42,42);var predicted:=Arr(100,42,42,100,-7);
 foreach var average in Arr(avMacro,avMicro,avWeighted) do
  Writeln(average,': Precision=',Metrics.Precision(actual,predicted,average).ToString('G17'),', Recall=',Metrics.Recall(actual,predicted,average).ToString('G17'),', F1=',Metrics.F1(actual,predicted,average).ToString('G17'));
end.