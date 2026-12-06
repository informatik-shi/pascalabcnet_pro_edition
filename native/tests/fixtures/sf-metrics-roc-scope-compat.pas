uses MetricsABC,LinearAlgebraML;
type CurvePair=(Vector,Vector);
type Holder=class
 function ROC(a,b:Vector):CurvePair:=(a,b);
 function AUC(a,b:Vector):real:=123;
end;
type Box=class
 Metrics:Holder;
 constructor Create;
 begin Metrics:=new Holder;end;
end;
begin
 var a:=new Vector(Arr(0.0,1.0));var b:=new Vector(Arr(0.2,0.8));
 var saved:(Vector,Vector)->CurvePair:=Metrics.ROC;var inferred:=Metrics.AUC;
 var (x,y):=saved(a,b);Writeln(x,'|',y,'|',inferred(a,b));
 var Metrics:=new Holder;Writeln(Metrics.AUC(a,b),'|',MetricsABC.Metrics.AUC(a,b),'|',Metrics.ROC(a,b).Item2);
 var MetricsABC:=new Box;Writeln(MetricsABC.Metrics.AUC(a,b),'|',MetricsABC.Metrics.ROC(a,b).Item1);
end.