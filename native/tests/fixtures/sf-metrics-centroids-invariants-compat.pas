uses MetricsABC,LinearAlgebraML;
begin
 for var n:=3 to 24 do begin
  var x:=new Matrix(n,1);var labels:=new integer[n];var counts:=new integer[2];
  for var i:=0 to n-1 do begin x[i,0]:=i;labels[i]:=i mod 2;Inc(counts[labels[i]]);end;
  var allPairs:=0.0;var within:=0.0;
  for var i:=0 to n-1 do for var j:=i+1 to n-1 do begin var d:=x[i,0]-x[j,0];allPairs+=d*d;if labels[i]=labels[j] then within+=d*d/counts[labels[i]];end;
  var between:=allPairs/n-within;var expectedCH:=if within=0 then real.PositiveInfinity else between/(within/(n-2));
  var scatter:=new real[2];
  for var i:=0 to n-1 do begin var displacement:=0.0;for var j:=0 to n-1 do if labels[i]=labels[j] then displacement+=x[i,0]-x[j,0];scatter[labels[i]]+=Abs(displacement/counts[labels[i]])/counts[labels[i]];end;
  var cross:=0.0;for var i:=0 to n-1 do if labels[i]=0 then for var j:=0 to n-1 do if labels[j]=1 then cross+=x[i,0]-x[j,0];
  var separation:=Abs(cross/(counts[0]*counts[1]));var expectedDB:=if separation=0 then real.PositiveInfinity else (scatter[0]+scatter[1])/separation;
  var actualCH:=Metrics.CalinskiHarabaszScore(x,labels);var actualDB:=Metrics.DaviesBouldinScore(x,labels);
  Writeln(n,'|',(actualCH=expectedCH) or (Abs(actualCH-expectedCH)<1e-12),'|',(actualDB=expectedDB) or (Abs(actualDB-expectedDB)<1e-12));
 end;
end.
