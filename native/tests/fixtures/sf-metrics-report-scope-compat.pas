uses MetricsABC;
type Labels=array of integer;
type Holder=class
 public
 function ClassificationReport(a,b:Labels):string:='user';
end;
type Scope=class
 public
 Metrics:Holder;
 constructor Create;begin Metrics:=new Holder;end;
end;
procedure Shadow;
begin
 var Metrics:=new Holder;Writeln(Metrics.ClassificationReport(Arr(0),Arr(0)));
 var MetricsABC:=new Scope;Writeln(MetricsABC.Metrics.ClassificationReport(Arr(0),Arr(0)));
end;
function First:Labels;begin Write('A');Result:=Arr(0,1);end;
function Second:Labels;begin Write('B');Result:=Arr(0,1);end;
begin
 var saved:(Labels,Labels)->string:=MetricsABC.Metrics.ClassificationReport;
 var inferred:=Metrics.ClassificationReport;
 var a:=Arr(2,0,1);var b:=Arr(1,0,2);
 Writeln(saved(a,b)=inferred(a,b),'|',(Pos('weighted avg',saved(a,b))>0));
 Writeln((Pos('macro avg',Metrics.ClassificationReport(First(),Second()))>0));
 Writeln(a.JoinIntoString(','),'|',b.JoinIntoString(','));
 Shadow;
end.
