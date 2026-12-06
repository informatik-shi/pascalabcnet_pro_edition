uses MetricsABC,LinearAlgebraML;
begin
 Vector.DefaultStringFormat:='G17';
 var truth:=new Vector(Arr(0.0,1.0,0.0,1.0,0.0,1.0));
 foreach var scores in Arr(Arr(0.0,-0.0,0.0,-0.0,0.0,-0.0),Arr(0.0,real.Epsilon,0.0,real.Epsilon,0.0,real.Epsilon),Arr(1.0,0.0,1.0,0.0,1.0,0.0),Arr(0.2,0.2,0.9,0.9,0.2,0.2)) do begin
  var p:=new Vector(scores);var (fpr,tpr):=Metrics.ROC(truth,p);
  Writeln(fpr,'|',tpr,'|',Metrics.AUC(truth,p).ToString('G17'));
 end;
 for var n:=2 to 32 do begin
  var labels:=new Vector(n);var p:=new Vector(n);
  for var i:=0 to n-1 do begin labels[i]:=i mod 2;p[i]:=((i*7+n) mod 5)/4;end;
  var (fpr,tpr):=Metrics.ROC(labels,p);var expected:=0.0;var pos:=0;var neg:=0;
  for var i:=0 to n-1 do if labels[i]=1 then begin
   pos+=1;
   for var j:=0 to n-1 do if labels[j]=0 then begin
    if p[i]>p[j] then expected+=1 else if p[i]=p[j] then expected+=0.5;
   end;
  end else neg+=1;
  expected/=pos*neg;
  var valid:=(fpr.Length=tpr.Length) and (fpr[0]=0) and (tpr[0]=0) and (fpr[fpr.Length-1]=1) and (tpr[tpr.Length-1]=1);
  for var i:=1 to fpr.Length-1 do valid:=valid and (fpr[i]>=fpr[i-1]) and (tpr[i]>=tpr[i-1]);
  Writeln(n,'|',valid,'|',Abs(Metrics.AUC(labels,p)-expected)<1e-14);
 end;
 var y:=new Vector(Arr(0.0,1.0,0.0,1.0));var p:=new Vector(Arr(0.2,0.7,0.8,0.9));
 var a:=Metrics.ROC(y,p);var b:=Metrics.ROC(y,p);a.Item1[0]:=7;a.Item2[0]:=8;
 Writeln(b.Item1,'|',b.Item2,'|',y,'|',p);
 Writeln(Metrics.AUC(Arr(0,1,0,1),Arr(0.2,0.7,0.8,0.9)).ToString('G17'),'|',Metrics.AUC(Arr(1,0,1,0),Arr(0.7,0.2,0.9,0.8)).ToString('G17'));
end.