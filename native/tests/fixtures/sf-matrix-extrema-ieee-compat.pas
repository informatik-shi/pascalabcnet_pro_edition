uses LinearAlgebraML;
begin
 var m:=new Matrix(2,3);
 m[0,0]:=-0.0;m[0,1]:=0.0;m[0,2]:=real.NaN;
 m[1,0]:=real.NaN;m[1,1]:=real.PositiveInfinity;m[1,2]:=real.NegativeInfinity;
 Writeln(m.ColumnMins,'|',m.ColumnMaxs,'|',m.RowMins,'|',m.RowMaxs);
 Writeln(m.RowArgMin(0),'|',m.RowArgMax(0),'|',m.RowArgMin(1),'|',m.RowArgMax(1));
 Writeln(m.ColumnArgMin(0),'|',m.ColumnArgMax(0),'|',m.ColumnArgMin(1),'|',m.ColumnArgMax(1),'|',m.ColumnArgMin(2),'|',m.ColumnArgMax(2));
 Writeln(1.0/m.RowMin(0),'|',1.0/m.RowMax(0),'|',1.0/m.ColumnMin(0),'|',1.0/m.ColumnMax(0));
 var noRows:=new Matrix(0,3);var noCols:=new Matrix(2,0);
 Writeln(noCols.ColumnMins,'|',noCols.ColumnMaxs);
 Writeln(noRows.ColumnSum(-100),'|',noRows.ColumnMean(-100),'|',noRows.ColumnVariance(-100),'|',noRows.ColumnStd(-100));
 Writeln(noCols.RowSum(1),'|',noCols.RowMean(1),'|',noCols.RowVariance(1),'|',noCols.RowStd(1));
 var sums:integer->real:=noRows.ColumnSum;Writeln(sums(integer.MaxValue));
end.
