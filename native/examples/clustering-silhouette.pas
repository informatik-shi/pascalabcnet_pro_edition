uses MetricsABC,LinearAlgebraML;
begin
  var points:=new Matrix(4,1);
  points[0,0]:=0;points[1,0]:=1;points[2,0]:=10;points[3,0]:=11;
  var labels:=Arr(0,0,1,1);
  Writeln(Metrics.SilhouetteSamples(points,labels).ToString(17));
  Writeln(Metrics.SilhouetteScore(points,labels).ToString('G17'));
end.
