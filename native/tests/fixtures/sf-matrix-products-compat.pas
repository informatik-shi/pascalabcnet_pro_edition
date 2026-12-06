uses LinearAlgebraML;
begin
 var data:=new real[2,3];data[0,0]:=1;data[0,1]:=2;data[0,2]:=3;data[1,0]:=4;data[1,1]:=5;data[1,2]:=6;var a:=new Matrix(data);
 var transposed:=a.Transpose;transposed[0,0]:=9;Writeln(a,'|',transposed,'|',transposed.RowCount,'|',transposed.ColCount);
 var saved:()->Matrix:=a.Transpose;a[0,0]:=7;Writeln(saved());
 var emptyRows:=new Matrix(0,3);var emptyColumns:=new Matrix(2,0);var firstTranspose:=emptyRows.Transpose;var secondTranspose:=emptyColumns.Transpose;Writeln(firstTranspose.RowCount,'|',firstTranspose.ColCount,'|',secondTranspose.RowCount,'|',secondTranspose.ColCount);
 var zero:=new Matrix(1,1);var infinity:=new Matrix(1,1);infinity[0,0]:=real.PositiveInfinity;var infiniteVector:=new Vector(Arr(real.PositiveInfinity));Writeln(zero*infinity,'|',zero*infiniteVector);
 var emptyA:=new Matrix(2,0);var emptyB:=new Matrix(0,3);var emptyVector:=new Vector(0);var emptyProduct:=emptyA*emptyB;Writeln(emptyProduct,'|',emptyA*emptyVector);
 var row:Matrix:=Arr(Arr(1e16,1.0,-1e16),Arr(0.0,0.0,0.0));var ones:=new Matrix(3,1);ones[0,0]:=1;ones[1,0]:=1;ones[2,0]:=1;var vectorOnes:=new Vector(Arr(1,1,1));Writeln(row*ones,'|',row*vectorOnes);
end.
