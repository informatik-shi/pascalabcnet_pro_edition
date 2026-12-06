uses MetricsABC;
begin
 foreach var ys in Arr(Arr(0,0,1,1),Arr(-7,-7,42,42),Arr(integer.MinValue,integer.MinValue,integer.MaxValue,integer.MaxValue)) do
  foreach var ps in Arr(Arr(0,0,0,0),Arr(0,1,0,1),Arr(0,0,1,1),Arr(1,1,0,0),Arr(1,1,1,1)) do begin
   var predictions:=new integer[4];for var i:=0 to 3 do predictions[i]:=if ps[i]=0 then ys[0] else ys[2];
   Writeln(Metrics.Accuracy(ys,predictions).ToString('G17'),'|',Metrics.Precision(ys,predictions).ToString('G17'),'|',Metrics.Recall(ys,predictions).ToString('G17'),'|',Metrics.F1(ys,predictions).ToString('G17'),'|',Metrics.Specificity(ys,predictions).ToString('G17'),'|',Metrics.BalancedAccuracy(ys,predictions).ToString('G17'));
  end;
 Writeln(Metrics.Accuracy(Arr(1,2,3,4),Arr(1,0,3,-4)).ToString('G17'));
 Writeln(Metrics.Accuracy(Arr(9,9),Arr(9,9)));
 Writeln(Metrics.Precision(Arr(5,5),Arr(9,9)),'|',Metrics.Recall(Arr(5,5),Arr(9,9)),'|',Metrics.Specificity(Arr(5,5),Arr(9,9)));
 var saved:(array of integer,array of integer)->real:=MetricsABC.Metrics.Accuracy;
 Writeln(saved(Arr(10,20,30),Arr(10,1,30)).ToString('G17'));
end.