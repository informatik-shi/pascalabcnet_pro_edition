uses MetricsABC,LinearAlgebraML;
begin
 var x:=new Matrix(4,1);x[0,0]:=0;x[1,0]:=1;x[2,0]:=10;x[3,0]:=11;var labels:=Arr(0,0,1,1);
 Writeln(Metrics.CalinskiHarabaszScore(x,labels).ToString('G17'),'|',Metrics.DaviesBouldinScore(x,labels).ToString('G17'));
 Writeln(Metrics.CalinskiHarabaszScore(new Matrix(3,0),Arr(0,0,1)).ToString('G17'),'|',Metrics.DaviesBouldinScore(new Matrix(3,0),Arr(0,0,1)).ToString('G17'));
 Writeln(Metrics.CalinskiHarabaszScore(new Matrix(4,2),labels).ToString('G17'),'|',Metrics.DaviesBouldinScore(new Matrix(4,2),labels).ToString('G17'));
 Writeln(Metrics.DaviesBouldinScore(x,Arr(0,1,2,3)).ToString('G17'));
 var y:=new Matrix(4,1);y[0,0]:=1e15;y[1,0]:=1e15+1;y[2,0]:=1e15+10;y[3,0]:=1e15+11;
 Writeln(Metrics.CalinskiHarabaszScore(y,labels).ToString('G17'),'|',Metrics.DaviesBouldinScore(y,labels).ToString('G17'));
 y[0,0]:=0;y[1,0]:=real.Epsilon;y[2,0]:=1e-310;y[3,0]:=2e-310;
 Writeln(Metrics.CalinskiHarabaszScore(y,labels).ToString('G17'),'|',Metrics.DaviesBouldinScore(y,labels).ToString('G17'));
 for var i:=0 to 3 do y[i,0]:=real.MaxValue;
 Writeln(Metrics.DaviesBouldinScore(y,labels).ToString('G17'));
end.
