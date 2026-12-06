uses MetricsABC;
function Ratio(a,b:integer):real:=if b=0 then 0.0 else a/b;
begin
 for var n:=2 to 32 do begin
  var y:=new integer[n];var p:=new integer[n];var correct:=0;
  for var i:=0 to n-1 do begin y[i]:=i mod 3;p[i]:=(i*7+n) mod 3;if y[i]=p[i] then correct+=1;end;
  var sumP:=0.0;var sumR:=0.0;var sumF:=0.0;var weightedP:=0.0;var weightedR:=0.0;var weightedF:=0.0;
  for var c:=0 to 2 do begin
   var trueCount:=0;var predCount:=0;var tp:=0;
   for var i:=0 to n-1 do begin if y[i]=c then trueCount+=1;if p[i]=c then predCount+=1;if (y[i]=c) and (p[i]=c) then tp+=1;end;
   var precision:=Ratio(tp,predCount);var recall:=Ratio(tp,trueCount);var f1:=if precision+recall=0 then 0.0 else 2*precision*recall/(precision+recall);
   sumP+=precision;sumR+=recall;sumF+=f1;weightedP+=precision*trueCount;weightedR+=recall*trueCount;weightedF+=f1*trueCount;
  end;
  var valid:=(Abs(Metrics.Precision(y,p,avMacro)-sumP/3)<1e-14) and (Abs(Metrics.Recall(y,p,avMacro)-sumR/3)<1e-14) and (Abs(Metrics.F1(y,p,avMacro)-sumF/3)<1e-14);
  valid:=valid and (Abs(Metrics.Precision(y,p,avWeighted)-weightedP/n)<1e-14) and (Abs(Metrics.Recall(y,p,avWeighted)-weightedR/n)<1e-14) and (Abs(Metrics.F1(y,p,avWeighted)-weightedF/n)<1e-14);
  valid:=valid and (Metrics.Precision(y,p,avMicro)=correct/n) and (Metrics.Recall(y,p,avMicro)=correct/n) and (Metrics.F1(y,p,avMicro)=correct/n);
  Writeln(n,'|',valid);
 end;
 var y:=Arr(10,20,30);var p:=Arr(30,20,10);Metrics.Precision(y,p,avMacro);Metrics.Recall(y,p,avWeighted);Metrics.F1(y,p,avMicro);Writeln(y.JoinIntoString(','),'|',p.JoinIntoString(','));
end.