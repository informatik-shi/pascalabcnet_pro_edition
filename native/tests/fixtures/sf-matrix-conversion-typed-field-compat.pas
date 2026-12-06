uses LinearAlgebraML;
type Container=class public value:LinearAlgebraML.Matrix:=Matrix(Arr(Arr(1),Arr(2)));function Matrix(values:array of array of integer):integer:=11;end;
begin var instanceValue:=new Container;Writeln(instanceValue.value);end.
