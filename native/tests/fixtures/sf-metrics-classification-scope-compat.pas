uses MetricsABC;
type Labels=array of integer;
type Holder=class
 function Accuracy(a,b:Labels):real:=123;
 function Precision(a,b:Labels):real:=456;
end;
type Box=class
 Metrics:Holder;
 constructor Create;
 begin Metrics:=new Holder;end;
end;
begin
 var a:=Arr(0,0,1,1);var b:=Arr(0,1,0,1);
 var saved:(Labels,Labels)->real:=Metrics.Precision;var inferred:=Metrics.Accuracy;
 Writeln(saved(a,b),'|',inferred(a,b),'|',MetricsABC.Metrics.F1(a,b).ToString('G17'));
 var precision:=Metrics.Precision;var recall:=Metrics.Recall;var f1:=Metrics.F1;Writeln(precision(a,b),'|',recall(a,b),'|',f1(a,b));
 var Metrics:=new Holder;Writeln(Metrics.Accuracy(a,b),'|',MetricsABC.Metrics.Accuracy(a,b),'|',Metrics.Precision(a,b));
 var MetricsABC:=new Box;Writeln(MetricsABC.Metrics.Accuracy(a,b),'|',MetricsABC.Metrics.Precision(a,b));
end.