uses LinearAlgebraML;
begin
 var m:=new Matrix(2,3);
 m[0,0]:=1;m[0,1]:=2;m[0,2]:=6;m[1,0]:=3;m[1,1]:=4;m[1,2]:=8;
 Writeln(m.ColumnMins,'|',m.ColumnMaxs,'|',m.RowMins,'|',m.RowMaxs);
 Writeln(m.RowSum(0),'|',m.RowMean(0),'|',m.RowVariance(0),'|',m.RowStd(0));
 Writeln(m.ColumnSum(1),'|',m.ColumnMean(1),'|',m.ColumnVariance(1),'|',m.ColumnStd(1));
 Writeln(m.RowMin(0),'|',m.RowMax(0),'|',m.RowArgMin(0),'|',m.RowArgMax(0));
 Writeln(m.ColumnMin(1),'|',m.ColumnMax(1),'|',m.ColumnArgMin(1),'|',m.ColumnArgMax(1));
 Vector.DefaultStringFormat:='G17';Writeln(m.RowVariances,'|',m.RowVariance(0).ToString('G17'));
 var rowstd:integer->real:=m.RowStd;var rowsstd:()->Vector:=m.RowStd;
 var colstd:integer->real:=m.ColumnStd;var colsstd:()->Vector:=m.ColumnStd;
 m[0,0]:=5;
 Writeln(rowstd(0),'|',rowsstd(),'|',colstd(0),'|',colsstd());
 var rowarg:integer->integer:=m.RowArgMax;var minimum:integer->real:=m.ColumnMin;var allmin:()->Vector:=m.ColumnMins;
 Writeln(rowarg(0),'|',minimum(0),'|',allmin());
 var independent:=m.RowMins;independent[0]:=99;Writeln(m,'|',independent);
end.
