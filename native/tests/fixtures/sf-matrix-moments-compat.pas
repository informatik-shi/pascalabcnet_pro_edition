uses LinearAlgebraML;
begin
  var m: Matrix := new Matrix(2,3);
  m[0,0]:=1; m[0,1]:=2; m[0,2]:=6; m[1,0]:=3; m[1,1]:=4; m[1,2]:=8;
  Writeln(m.ColumnSums,'|',m.RowSums);
  Writeln(m.ColumnMeans,'|',m.RowMeans);
  Writeln(m.ColumnVariances,'|',m.RowVariances);
  Writeln(m.ColumnStd,'|',m.RowStd);
  Vector.DefaultStringFormat:='G17';Writeln(m.RowVariances);Vector.DefaultStringFormat:='smart';
  var sums: ()->Vector := m.ColumnSums;
  var means: ()->Vector := m.RowMeans;
  var deviations: ()->Vector := m.ColumnStd;
  m[0,0] := 5;
  Writeln(sums(),'|',means(),'|',deviations());
  var independent := m.RowSums;
  independent[0] := 99;
  Writeln(m,'|',independent);
  var zeroRows := new Matrix(0,3);
  var zeroCols := new Matrix(2,0);
  Writeln(zeroRows.ColumnSums,'|',zeroRows.RowSums,'|',zeroCols.ColumnSums,'|',zeroCols.RowSums);
  Writeln(zeroCols.ColumnMeans,'|',zeroCols.ColumnVariances,'|',zeroCols.ColumnStd);
end.
