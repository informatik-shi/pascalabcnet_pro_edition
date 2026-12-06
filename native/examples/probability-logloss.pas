uses MetricsABC, LinearAlgebraML;
begin
 var actual:=new Vector(Arr(0.0,1.0,1.0,0.0));
 var probability:=new Vector(Arr(0.1,0.8,0.7,0.2));
 Writeln('LogLoss: ',Metrics.LogLoss(actual,probability).ToString('G17'));
 Writeln('Предсказания без ошибок: ',Metrics.LogLoss(Arr(0,1),Arr(0.0,1.0)).ToString('G17'));
end.
