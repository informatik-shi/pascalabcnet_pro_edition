uses MetricsABC, LinearAlgebraML;
begin
 var truth:=new Vector(Arr(0.0,1.0,1.0,0.0));var probability:=new Vector(Arr(0.1,0.8,0.7,0.2));
 Writeln(Metrics.LogLoss(truth,probability).ToString('G17'),'|',truth,'|',probability);
 var saved:(Vector,Vector)->real:=MetricsABC.Metrics.LogLoss;Writeln(saved(truth,probability).ToString('G17'));
 Writeln(Metrics.LogLoss(Arr(0,1),Arr(0.5,0.5)).ToString('G17'));
 Writeln(Metrics.LogLoss(Arr(0.0,1.0),Arr(0.0,1.0)).ToString('G17'));
 Writeln(Metrics.LogLoss(Arr(1.0,0.0),Arr(0.0,1.0)).ToString('G17'));
 foreach var p in Arr(0.0,1e-20,1e-15,0.25,0.5,0.75,1.0-1e-15,1.0) do
  Writeln(p.ToString('G17'),'|',Metrics.LogLoss(Arr(1.0),Arr(p)).ToString('G17'));
end.
