uses LinearAlgebraML;
type Matrix=class public value:=8;end;
begin var localValue:=new Matrix;var nativeValue:=new LinearAlgebraML.Matrix(1,1);Writeln(localValue.value,'|',nativeValue.RowCount);end.
