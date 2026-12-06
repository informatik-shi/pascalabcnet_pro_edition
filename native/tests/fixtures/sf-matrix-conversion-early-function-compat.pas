uses LinearAlgebraML;
function Matrix(values:array of array of integer):integer:=13;
type Container=class public value:=Matrix(Arr(Arr(1),Arr(2)));end;
begin var instanceValue:=new Container;Writeln(instanceValue.value);end.
