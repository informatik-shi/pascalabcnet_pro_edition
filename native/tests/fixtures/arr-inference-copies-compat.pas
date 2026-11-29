program ArrInferenceCopies;
var calls:integer;
function MakeValues:array of integer;
begin Inc(calls);Write('A');Result:=Arr(4,5);end;
type R=record public n:integer;shared:array of integer;end;MatrixType=array[,] of integer;
begin
 var copied:=Arr(MakeValues());Writeln('|',calls,'|',copied);
 var value:R;value.n:=7;value.shared:=Arr(1);
 var source:=Arr(value);var resultValue:=Arr(source);
 resultValue[0].n:=9;resultValue[0].shared[0]:=8;
 Writeln(source[0].n,'|',resultValue[0].n,'|',value.shared[0],'|',source=resultValue);
 var matrix:=new integer[1,2];matrix[0,1]:=3;
 var outer:=Arr&<MatrixType>(matrix);Writeln(outer.GetType.GetElementType.Name,'|',outer.Length,'|',outer[0]=matrix);
 var matrices:=Arr(matrix,matrix);Writeln(matrices.Length,'|',matrices[0]=matrix);
 var rows:=Arr&<array of integer>(Arr(1));foreach var row in rows do row[0]:=7;Writeln(rows[0][0]);
end.
