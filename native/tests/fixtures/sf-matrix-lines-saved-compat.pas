uses LinearAlgebraML;
begin
 var value:=new Matrix(1,2);value[0,0]:=1;value[0,1]:=2;
 var row:integer->array of real:=value.Row;var column:integer->array of real:=value.Col;var vectorRow:integer->Vector:=value.GetRow;var head:integer->Matrix:=value.Head;var slice:(integer,integer)->Matrix:=value.RowSlice;
 value[0,0]:=9;Writeln(row(0),'|',column(0),'|',vectorRow(0),'|',head(1),'|',slice(0,1));
end.
