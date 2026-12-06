uses MetricsABC;
begin
 var points:=new real[4,1];points[0,0]:=0;points[1,0]:=1;points[2,0]:=10;points[3,0]:=11;var labels:=Arr(7,7,-10,-10);
 var ch:=Metrics.CalinskiHarabaszScore;var db:=Metrics.DaviesBouldinScore;
 Writeln(ch(points,labels).ToString('G17'),'|',db(points,labels).ToString('G17'));
 Writeln(points[0,0],'|',points[3,0],'|',labels.JoinIntoString(','));
end.
