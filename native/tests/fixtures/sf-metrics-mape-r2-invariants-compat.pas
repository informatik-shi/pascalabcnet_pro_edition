uses MetricsABC, LinearAlgebraML;
begin
 for var n:=1 to 8 do begin
  var a:=new Vector(n);var b:=new Vector(n);
  for var i:=0 to n-1 do begin a[i]:=i+1;b[i]:=a[i]+(i mod 3-1)/7;end;
  Writeln(n,'|',Metrics.MAPE(a,b).ToString('G17'),'|',Metrics.R2(a,b).ToString('G17'));
 end;
 Writeln('tiny-r2|',Metrics.R2(Arr(1e-300,1e-300),Arr(-1e-300,-1e-300)));
end.
