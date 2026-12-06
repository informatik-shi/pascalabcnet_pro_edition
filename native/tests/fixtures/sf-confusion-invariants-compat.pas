uses MetricsABC;
begin
 for var n:=1 to 32 do begin
  var y:=new integer[n];var p:=new integer[n];for var i:=0 to n-1 do begin y[i]:=(i mod 4)*17-30;p[i]:=((i*3+n) mod 4)*17-30;end;
  var cm:=new ConfusionMatrix(y,p);var valid:=Abs(cm.Accuracy-Metrics.Accuracy(y,p))<1e-14;
  for var c:=0 to cm.ClassCount-1 do begin
   var labelValue:=cm.GetLabel(c);var trueCount:=0;var predCount:=0;var correct:=0;
   for var i:=0 to n-1 do begin if y[i]=labelValue then trueCount+=1;if p[i]=labelValue then predCount+=1;if (y[i]=labelValue) and (p[i]=labelValue) then correct+=1;end;
   valid:=valid and (cm.GetIndex(labelValue)=c) and (cm.TPForClass(c)=correct) and (cm.FNForClass(c)=trueCount-correct) and (cm.FPForClass(c)=predCount-correct);
  end;
  Writeln(n,'|',valid);
 end;
 var y:=Arr(1,2,3);var p:=Arr(3,2,1);var cm:=new ConfusionMatrix(y,p,Arr&<string>('b','a','a'));
 Writeln(cm.ToString(Rows,true));
 y[0]:=99;p[0]:=99;Writeln(cm.Labels.JoinIntoString(','),'|',cm.Matrix[0,2]);
end.