uses MetricsABC;
type Extended=class(ConfusionMatrix)
public
 constructor Create(y,p:array of integer);
 begin inherited Create(y,p);end;
 function ToString:string;override:='custom';
end;
begin
 var cm:=new Extended(Arr(0,1),Arr(0,1));var base:ConfusionMatrix:=cm;var boxed:object:=cm;
 Writeln(cm.ClassCount,'|',base.GetIndex(1),'|',boxed.ToString,'|',base.ToString);
 base.Println(Rows);
end.
