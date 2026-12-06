uses MetricsABC, LinearAlgebraML;
begin
 for var n:=1 to 12 do begin
  var a:=new Vector(n);var b:=new Vector(n);
  for var i:=0 to n-1 do begin a[i]:=i/3;b[i]:=a[i]+((i*7) mod 11-5)/7;end;
  Writeln(n,'|',Metrics.MedianAE(a,b).ToString('G17'),'|',a,'|',b);
 end;
 Writeln(Metrics.MedianAE(Arr(0.0,0.0),Arr(1e308,1e308)));
end.
