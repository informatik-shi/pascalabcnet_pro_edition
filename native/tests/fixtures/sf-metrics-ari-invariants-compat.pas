uses MetricsABC;
begin
 for var n:=2 to 32 do begin
  var y:=new integer[n];var p:=new integer[n];
  for var i:=0 to n-1 do begin y[i]:=(i mod 3)*17-30;p[i]:=((i*3+n) mod 4)*19-100;end;
  var both:=0;var sameTrue:=0;var samePred:=0;
  for var i:=0 to n-1 do for var j:=i+1 to n-1 do begin
   var a:=y[i]=y[j];var b:=p[i]=p[j];if a then Inc(sameTrue);if b then Inc(samePred);if a and b then Inc(both);
  end;
  var total:=n*(n-1)/2.0;var expected:=(real(sameTrue)*samePred)/total;var maximum:=0.5*(sameTrue+samePred);var denominator:=maximum-expected;
  var reference:=if denominator=0 then (if both=maximum then 1.0 else 0.0) else (both-expected)/denominator;
  var actual:=Metrics.AdjustedRandIndex(y,p);
  Writeln(n,'|',Abs(actual-reference)<1e-14,'|',Abs(actual-Metrics.AdjustedRandIndex(p,y))<1e-14);
 end;
end.
