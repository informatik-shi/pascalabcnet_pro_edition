uses LinearAlgebraML;
begin
 var m:=new Matrix(3,2);
 m[0,0]:=1e16;m[1,0]:=1;m[2,0]:=-1e16;
 m[0,1]:=1;m[1,1]:=2;m[2,1]:=3;
 Vector.DefaultStringFormat:='G17';
 Writeln(m.ColumnSums,'|',m.ColumnMeans,'|',m.ColumnVariances,'|',m.ColumnStd);
 var huge:=new Matrix(1,2);huge[0,0]:=1e308;huge[0,1]:=1e308;
 Writeln(huge.RowSums,'|',huge.RowMeans,'|',huge.RowVariances,'|',huge.RowStd);
 var special:=new Matrix(2,2);special[0,0]:=real.NaN;special[0,1]:=real.PositiveInfinity;special[1,0]:=1;special[1,1]:=real.NegativeInfinity;
 Writeln(special.ColumnSums,'|',special.ColumnMeans,'|',special.ColumnVariances,'|',special.ColumnStd);
 Writeln(special.RowSums,'|',special.RowMeans,'|',special.RowVariances,'|',special.RowStd);
end.
