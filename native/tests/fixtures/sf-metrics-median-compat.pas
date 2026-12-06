uses MetricsABC, LinearAlgebraML;
begin
 var a:=new Vector(Arr(1.0,2.0,3.0,4.0,5.0));var b:=new Vector(Arr(2.0,6.0,3.0,-5.0,3.0));
 Writeln(Metrics.MedianAE(a,b).ToString('G17'),'|',a,'|',b);
 Writeln(Metrics.MedianAE(Arr(1.0,2.0,3.0,4.0),Arr(2.0,6.0,3.0,-5.0)).ToString('G17'));
 Writeln(Metrics.MedianAE(Arr(-3.0),Arr(2.0)));
 Writeln(Metrics.MedianAE(a,a));
 var saved:(Vector,Vector)->real:=MetricsABC.Metrics.MedianAE;Writeln(saved(a,b));
 Writeln(Metrics.MedianAE(Arr(1e308,1e308),Arr(-1e308,-1e308)));
 Writeln(Metrics.MedianAE(Arr(1e-300,1e-300),Arr(-1e-300,-1e-300)).ToString('G17'));
end.
