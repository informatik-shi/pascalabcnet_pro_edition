uses LinearAlgebraML;
type Container=class public value:=Matrix(Arr(Arr(1,2),Arr(3)));end;
 Holder=class public function Matrix(values:array of array of integer):integer:=8;end;
begin
 var instanceValue:=new Container;Writeln(instanceValue.value,'|',instanceValue.value.RowCount);
 var LinearAlgebraML:=new Holder;Writeln(LinearAlgebraML.Matrix(Arr(Arr(1),Arr(2))));
end.
