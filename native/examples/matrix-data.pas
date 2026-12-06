uses LinearAlgebraML;
begin
  var rows:=Arr(new Vector(Arr(1,2)),new Vector(Arr(3,4)));
  var table:=new Matrix(rows);
  Writeln('Матрица: ',table);
  Writeln('Размер: ',table.RowCount,' x ',table.ColCount);
  var copy:=table.Clone;copy[0,0]:=99;
  Writeln('Копия: ',copy);
  Writeln('Исходная: ',table);
end.
