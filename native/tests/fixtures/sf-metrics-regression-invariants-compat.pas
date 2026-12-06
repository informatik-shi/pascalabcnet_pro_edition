uses MetricsABC, LinearAlgebraML;
begin
 for var n:=1 to 8 do begin
  var a:=new Vector(n);var b:=new Vector(n);
  for var i:=0 to n-1 do begin a[i]:=(i-n/2)/7;b[i]:=a[i]+(i mod 3-1)/11;end;
  Writeln(n,'|',Metrics.MSE(a,b).ToString('G17'),'|',Metrics.RMSE(a,b).ToString('G17'),'|',Metrics.MAE(a,b).ToString('G17'));
 end;
 var a:=new Vector(Arr(1e-300));var b:=new Vector(Arr(-1e-300));
 Writeln('tiny|',Metrics.MSE(a,b).ToString('G17'),'|',Metrics.RMSE(a,b).ToString('G17'),'|',Metrics.MAE(a,b).ToString('G17'));
end.
