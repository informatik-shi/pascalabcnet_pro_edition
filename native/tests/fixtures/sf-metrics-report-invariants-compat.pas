uses MetricsABC;
function Ratio(a,b:integer):real:=if b=0 then 0.0 else a/b;
begin
 for var n:=1 to 32 do begin
  var y:=new integer[n];var p:=new integer[n];
  for var i:=0 to n-1 do begin y[i]:=(i mod 3)*17-30;p[i]:=((i*3+n) mod 4)*17-30;end;
  var text:=Metrics.ClassificationReport(y,p);
  var cm:=new ConfusionMatrix(y,p);var lines:=new List<string>;var line:='';
  foreach var ch in text do if ch=#10 then begin lines.Add(line);line:='';end else if ch<>#13 then line+=ch;
  lines.Add(line);
  var ok:=lines.Count=cm.ClassCount+6;
  for var c:=0 to cm.ClassCount-1 do begin
   var support:=0;var predicted:=0;var tp:=0;var classLabel:=cm.GetLabel(c);
   for var i:=0 to n-1 do begin if y[i]=classLabel then Inc(support);if p[i]=classLabel then Inc(predicted);if (y[i]=classLabel) and (p[i]=classLabel) then Inc(tp);end;
   var pr:=Ratio(tp,predicted);var re:=Ratio(tp,support);var f:=if pr+re=0 then 0.0 else 2*pr*re/(pr+re);
   var expected:=classLabel.ToString.PadLeft(12)+'  '+pr.ToString('F2').PadLeft(9)+'  '+re.ToString('F2').PadLeft(6)+'  '+f.ToString('F2').PadLeft(8)+'  '+support.ToString.PadLeft(7);
   ok:=ok and (lines[c+2]=expected);
  end;
  Writeln(n,'|',ok);
 end;
end.
