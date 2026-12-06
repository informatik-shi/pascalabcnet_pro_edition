uses MetricsABC, LinearAlgebraML;
begin
 for var n:=1 to 8 do begin
  var a:=new Vector(n);var b:=new Vector(n);
  for var i:=0 to n-1 do begin a[i]:=i mod 2;b[i]:=(i+1)/(n+2);end;
  Writeln(n,'|',Metrics.LogLoss(a,b).ToString('G17'),'|',a,'|',b);
 end;
 Writeln(Metrics.LogLoss(Arr(0,1),Arr(0.1,0.9))<Metrics.LogLoss(Arr(0,1),Arr(0.9,0.1)));
end.
