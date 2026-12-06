uses LinearAlgebraML;
begin
 var data:=new real[2,3];data[0,0]:=1;data[0,1]:=2;data[0,2]:=3;data[1,0]:=4;data[1,1]:=5;data[1,2]:=6;var value:=new Matrix(data);
 Writeln(value.RowToArray(0),'|',value.Row(1),'|',value.Col(0),'|',value.GetRow(0),'|',value.GetCol(2));
 Writeln(value.Head(1),'|',value.RowSlice(1,1));var empty:=value.RowSlice(2,0);Writeln(empty.RowCount,'|',empty.ColCount,'|',empty);
 var row:=value.Row(0);var vectorRow:=value.GetRow(0);var head:=value.Head(1);row[0]:=99;vectorRow[0]:=77;head[0,0]:=88;Writeln(value,'|',row,'|',vectorRow,'|',head);
 var noRows:=new Matrix(0,3);var noCols:=new Matrix(2,0);Writeln(noRows.Col(1),'|',noRows.GetCol(1),'|',noCols.Row(1),'|',noCols.GetRow(1));
end.
