uses MetricsABC;
type CM=MetricsABC.ConfusionMatrix;
type ConfusionMatrix=record marker:integer;end;
type Holder=class
 ConfusionMatrix:CM;
 constructor Create;
 begin ConfusionMatrix:=new CM(Arr(0,1),Arr(0,1));end;
end;
procedure TestNamespaceShadow;
begin var MetricsABC:=new Holder;Writeln(MetricsABC.ConfusionMatrix.ClassCount);end;
begin
 var local:ConfusionMatrix;local.marker:=7;
 var item:=new CM(Arr(-7,42),Arr(-7,42));var saved:integer->integer:=item.GetIndex;
 var savedText:()->string:=item.ToString;var options:(MatrixNormalization,boolean)->string:=item.ToString;
 Writeln(local.marker,'|',saved(-7),'|',savedText()=options(MatrixNormalization.None,false));
 var boxed:object:=item;var again:=MetricsABC.ConfusionMatrix(boxed);Writeln(again=item,'|',CM(boxed)=item,'|',typeof(CM).FullName);
 item:=new CM(Arr(10,20),Arr(10,20));Writeln(saved(42));
 TestNamespaceShadow;
end.
