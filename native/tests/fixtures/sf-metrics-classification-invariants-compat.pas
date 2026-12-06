uses MetricsABC;
function Ratio(a,b:integer):real:=if b=0 then 0.0 else a/b;
begin
 for var n:=2 to 32 do begin
  var y:=new integer[n];var p:=new integer[n];var tp:=0;var fp:=0;var fn:=0;var tn:=0;var correct:=0;
  for var i:=0 to n-1 do begin
   y[i]:=if i mod 2=0 then -17 else 900;
   p[i]:=if (i*7+n) mod 5<2 then -17 else 900;
   if y[i]=p[i] then correct+=1;
   if y[i]=900 then begin if p[i]=900 then tp+=1 else fn+=1;end
   else if p[i]=900 then fp+=1 else tn+=1;
  end;
  var precision:=Ratio(tp,tp+fp);var recall:=Ratio(tp,tp+fn);var f1:=if precision+recall=0 then 0.0 else 2*precision*recall/(precision+recall);var specificity:=Ratio(tn,tn+fp);
  Writeln(n,'|',(Metrics.Accuracy(y,p)=correct/n) and (Metrics.Precision(y,p)=precision) and (Metrics.Recall(y,p)=recall) and (Metrics.F1(y,p)=f1) and (Metrics.Specificity(y,p)=specificity) and (Metrics.BalancedAccuracy(y,p)=(recall+specificity)/2));
 end;
 var y:=Arr(0,0,1,1);var p:=Arr(0,1,0,1);Metrics.Precision(y,p);Metrics.Recall(y,p);Metrics.F1(y,p);Metrics.Specificity(y,p);Metrics.BalancedAccuracy(y,p);Metrics.Accuracy(y,p);
 Writeln(y.JoinIntoString(','),'|',p.JoinIntoString(','));
end.