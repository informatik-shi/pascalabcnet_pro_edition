uses MetricsABC;
procedure Show(y,p:array of integer);
begin
 foreach var average in Arr(avMacro,avMicro,avWeighted,Averaging(42)) do
  Writeln(average,'|',Metrics.Precision(y,p,average).ToString('G17'),'|',Metrics.Recall(y,p,average).ToString('G17'),'|',Metrics.F1(y,p,average).ToString('G17'));
end;
begin
 Show(Arr(0,0,1,1),Arr(0,1,0,1));
 Show(Arr(10,10,20,20,30,30),Arr(10,20,20,30,10,30));
 Show(Arr(-7,-7,42,42,42),Arr(100,42,42,100,-7));
 Show(Arr(9,9),Arr(9,9));
 Show(Arr(integer.MinValue,integer.MaxValue),Arr(integer.MaxValue,integer.MinValue));
 var saved:(array of integer,array of integer,Averaging)->real:=MetricsABC.Metrics.Precision;
 Writeln(saved(Arr(0,1),Arr(0,1),avMacro));
end.