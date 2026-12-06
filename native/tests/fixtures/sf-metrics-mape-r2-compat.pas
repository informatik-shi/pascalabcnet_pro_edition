uses MetricsABC, LinearAlgebraML;
begin
 var a:=new Vector(Arr(1.0,2.0,3.0,4.0));var b:=new Vector(Arr(2.0,2.0,1.0,5.0));
 Writeln(Metrics.MAPE(a,b).ToString('G17'),'|',Metrics.R2(a,b).ToString('G17'));
 var zeros:=new Vector(Arr(0.0,2.0,0.0,4.0));var predicted:=new Vector(Arr(100.0,2.0,-100.0,8.0));
 Writeln(Metrics.MAPE(zeros,predicted),'|',zeros,'|',predicted);
 var constant:=new Vector(Arr(5.0,5.0,5.0));
 Writeln(Metrics.R2(constant,constant),'|',Metrics.R2(constant,new Vector(3)));
 Writeln(Metrics.R2(Arr(3.0),Arr(4.0)),'|',Metrics.R2(Arr(3.0),Arr(3.0)));
 Writeln(Metrics.MAPE(Arr(-1.0,-2.0),Arr(1.0,2.0)));
 var saved:(Vector,Vector)->real:=MetricsABC.Metrics.MAPE;var savedR2:=Metrics.R2;
 Writeln(saved(a,b).ToString('G17'),'|',savedR2(a,b).ToString('G17'));
 Writeln(Metrics.MAPE(Arr(1e-300),Arr(1e308)),'|',Metrics.R2(Arr(1e308,1e308),Arr(-1e308,-1e308)));
end.
