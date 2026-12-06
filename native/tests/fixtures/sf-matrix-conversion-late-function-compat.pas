uses LinearAlgebraML;
type Container=class public value:=Matrix(Arr(Arr(1),Arr(2)));end;
function Matrix(values:array of array of integer):integer:=12;
begin var instanceValue:=new Container;Writeln(instanceValue.value);end.
