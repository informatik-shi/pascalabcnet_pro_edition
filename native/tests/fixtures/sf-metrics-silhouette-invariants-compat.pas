uses MetricsABC,LinearAlgebraML;
begin
 for var n:=2 to 18 do begin
  var x:=new Matrix(n,2);var labels:=new integer[n];
  for var i:=0 to n-1 do begin x[i,0]:=((i*7+n) mod 11)-5.0;x[i,1]:=(i mod 4)*0.5;labels[i]:=i mod 3;end;
  var samples:=Metrics.SilhouetteSamples(x,labels);var total:=0.0;var ok:=true;
  for var i:=0 to n-1 do begin
   var ownSum:=0.0;var ownCount:=0;var best:=real.MaxValue;
   for var target:=0 to 2 do begin
    var sum:=0.0;var count:=0;
    for var j:=0 to n-1 do if (j<>i) and (labels[j]=target) then begin
     var d0:=x[i,0]-x[j,0];var d1:=x[i,1]-x[j,1];sum+=Sqrt(d0*d0+d1*d1);Inc(count);
    end;
    if target=labels[i] then begin ownSum:=sum;ownCount:=count;end else if count>0 then best:=Min(best,sum/count);
   end;
   var expected:=0.0;if ownCount>0 then begin var a:=ownSum/ownCount;var denominator:=Max(a,best);if denominator<>0 then expected:=(best-a)/denominator;end;
   ok:=ok and (Abs(samples[i]-expected)<1e-14);total+=samples[i];
  end;
  Writeln(n,'|',ok,'|',Abs(Metrics.SilhouetteScore(x,labels)-total/n)<1e-14);
 end;
end.
