uses LinearAlgebraML;
begin
 var zeroColumns:=new Matrix(2,0);var wrapped:=zeroColumns.RowSlice(MaxInt,1);Writeln(wrapped.RowCount,'|',wrapped.ColCount,'|',wrapped);
 var value:=new Matrix(1,1);value[0,0]:=1.2345678901234567;Writeln(value.Row(0),'|',value.GetRow(0));
 Vector.DefaultStringFormat:='F3';Writeln(value.Col(0),'|',value.GetCol(0));
 var first:=value.Row(0);var second:=value.Row(0);var vectorFirst:=value.GetRow(0);var vectorSecond:=value.GetRow(0);Writeln(Object(first)=Object(second),'|',Object(vectorFirst)=Object(vectorSecond));
end.
