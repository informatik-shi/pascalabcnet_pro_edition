uses MetricsABC,LinearAlgebraML;
begin
 var x:=new Matrix(4,1);x[0,0]:=0;x[1,0]:=1;x[2,0]:=10;x[3,0]:=11;
 var labels:=Arr(10,10,-7,-7);var samples:=Metrics.SilhouetteSamples(x,labels);
 Writeln(samples.ToString(17),'|',Metrics.SilhouetteScore(x,labels).ToString('G17'));
 Writeln(Metrics.SilhouetteSamples(x,Arr(0,1,2,3)).ToString(17));
 Writeln(Metrics.SilhouetteSamples(new Matrix(3,0),Arr(0,0,1)).ToString(17));
 var same:=new Matrix(4,2);Writeln(Metrics.SilhouetteSamples(same,Arr(0,0,1,1)).ToString(17));
 x[0,0]:=-real.MaxValue;x[1,0]:=real.MaxValue;x[2,0]:=0;x[3,0]:=1;
 Writeln(Metrics.SilhouetteSamples(x,labels).ToString(17),'|',Metrics.SilhouetteScore(x,labels).ToString('G17'));
 Writeln(Metrics.SilhouetteSamples(x,Arr(0,1,2,3)).ToString(17));
 x[0,0]:=0;x[1,0]:=real.Epsilon;x[2,0]:=1e-310;x[3,0]:=2e-310;Writeln(Metrics.SilhouetteSamples(x,labels).ToString(17));
end.
