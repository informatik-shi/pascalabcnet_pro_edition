uses MetricsABC;
type Labels=array of integer;
type AvgAlias=MetricsABC.Averaging;
type Holder=class
 function Precision(a,b:Labels;mode:AvgAlias):real:=123;
end;
type Box=class
 Metrics:Holder;
 constructor Create;
 begin Metrics:=new Holder;end;
end;
begin
 var a:=Arr(10,20,30);var b:=Arr(30,20,10);
 var saved:(Labels,Labels,AvgAlias)->real:=Metrics.Precision;
 var savedRecall:(Labels,Labels,AvgAlias)->real:=MetricsABC.Metrics.Recall;
 var savedF1:(Labels,Labels,AvgAlias)->real:=Metrics.F1;
 Writeln(saved(a,b,avMacro).ToString('G17'),'|',savedRecall(a,b,avMicro).ToString('G17'),'|',savedF1(a,b,avWeighted).ToString('G17'));
 var binary:=Metrics.Precision;Writeln(binary(Arr(0,1),Arr(0,1)));
 var Metrics:=new Holder;Writeln(Metrics.Precision(a,b,avMacro),'|',MetricsABC.Metrics.Precision(a,b,avMacro));
 var MetricsABC:=new Box;Writeln(MetricsABC.Metrics.Precision(a,b,avMacro));
end.