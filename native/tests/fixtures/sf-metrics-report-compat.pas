uses MetricsABC;
begin
 Writeln('binary');Writeln(Metrics.ClassificationReport(Arr(0,0,1,1,1),Arr(0,1,1,1,0)));Writeln('---');
 Writeln('predicted-only');Writeln(MetricsABC.Metrics.ClassificationReport(Arr(-10,-10,-10),Arr(-10,30,30)));Writeln('---');
 Writeln('single');Writeln(Metrics.ClassificationReport(Arr(42),Arr(42)));Writeln('---');
 var saved:(array of integer,array of integer)->string:=Metrics.ClassificationReport;
 Writeln(saved(Arr(integer.MinValue,0,integer.MaxValue),Arr(0,0,integer.MaxValue)));
end.
