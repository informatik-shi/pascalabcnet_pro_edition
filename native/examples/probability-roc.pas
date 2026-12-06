uses MetricsABC,LinearAlgebraML;
begin
 var actual:=new Vector(Arr(0.0,0.0,1.0,1.0));
 var probability:=new Vector(Arr(0.1,0.4,0.35,0.8));
 var (fpr,tpr):=Metrics.ROC(actual,probability);
 Writeln('Доля ложных срабатываний: ',fpr);
 Writeln('Доля верных срабатываний: ',tpr);
 Writeln('AUC: ',Metrics.AUC(actual,probability));
end.