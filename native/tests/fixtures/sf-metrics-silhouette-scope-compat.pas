uses MetricsABC,LinearAlgebraML;
type M=Matrix;
type GroupLabels=array of integer;
type Holder=class
 public
 function SilhouetteScore(x:M;y:GroupLabels):real:=123;
end;
procedure Shadow;
begin var Metrics:=new Holder;Writeln(Metrics.SilhouetteScore(nil,nil));end;
begin
 var samplesFn:(M,GroupLabels)->Vector:=MetricsABC.Metrics.SilhouetteSamples;
 var scoreFn:=Metrics.SilhouetteScore;
 var points:=new M(4,1);points[0,0]:=0;points[1,0]:=1;points[2,0]:=10;points[3,0]:=11;
 var labels:=Arr(9,9,-7,-7);var samples:=samplesFn(points,labels);var kept:=samples.Clone;
 Writeln(samples.ToString(17),'|',scoreFn(points,labels).ToString('G17'));
 var data:=points.Data;Writeln(Metrics.SilhouetteScore(data,labels).ToString('G17'));
 points[0,0]:=999;labels[0]:=-7;Writeln(samples.ToString(17)=kept.ToString(17));
 Writeln(samplesFn(points,labels)<>samplesFn(points,labels));
 Shadow;
end.
