uses LinearAlgebraML;
type Table=LinearAlgebraML.Matrix;
 Container=class public value:=new Matrix(1,2);end;
function Make:Table;begin Write('F');Result:=new Table(1,2);Result[0,0]:=3;end;
procedure Change(value:Table);begin value[0,1]:=7;end;
begin
 var value:=Make;Change(value);var copied:()->array[,] of real:=value.ToArray2D;var clone:()->Table:=value.Clone;
 value[0,0]:=5;Writeln('|',copied()[0,0],'|',clone(),'|',value.GetType.FullName);
 var ownerValue:=new Container;Writeln(ownerValue.value.RowCount,'|',ownerValue.value.ColCount);
 var other:=new LinearAlgebraML.Matrix(1,1);other[0,0]:=9;Writeln(other);
end.
