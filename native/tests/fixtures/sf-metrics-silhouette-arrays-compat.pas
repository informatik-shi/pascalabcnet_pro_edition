uses MetricsABC;
begin
 var points:=new real[4,1];points[0,0]:=0;points[1,0]:=1;points[2,0]:=10;points[3,0]:=11;
 var labels:=Arr(7,7,-10,-10);var sampleFn:=Metrics.SilhouetteSamples;var scoreFn:=Metrics.SilhouetteScore;
 Writeln(sampleFn(points,labels).ToString(17),'|',scoreFn(points,labels).ToString('G17'));
 Writeln(points[0,0],'|',points[3,0],'|',labels.JoinIntoString(','));
end.
