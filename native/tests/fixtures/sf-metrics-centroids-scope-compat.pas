uses MetricsABC,LinearAlgebraML;
type M=Matrix;
type LabelArray=array of integer;
type Holder=class
 public
 function CalinskiHarabaszScore(x:M;y:LabelArray):real:=123;
end;
procedure Shadow;
begin var Metrics:=new Holder;Writeln(Metrics.CalinskiHarabaszScore(nil,nil));end;
begin
 var ch:(M,LabelArray)->real:=MetricsABC.Metrics.CalinskiHarabaszScore;var db:=Metrics.DaviesBouldinScore;
 var points:=new M(4,1);points[0,0]:=0;points[1,0]:=1;points[2,0]:=10;points[3,0]:=11;var groups:=Arr(9,9,-7,-7);
 Writeln(ch(points,groups).ToString('G17'),'|',db(points,groups).ToString('G17'));
 var data:=points.Data;Writeln(Metrics.CalinskiHarabaszScore(data,groups).ToString('G17'),'|',Metrics.DaviesBouldinScore(data,groups).ToString('G17'));
 Writeln(points[0,0],'|',points[3,0],'|',groups.JoinIntoString(','));
 Shadow;
end.
