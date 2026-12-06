uses LinearAlgebraML;
type Container=class
 public
  value:=Matrix.Identity(2);
end;
begin
 var box:=new Container;
 var sum:()->Vector:=box.value.RowSums;
 var mean:()->Vector:=box.value.ColumnMeans;
 var variance:()->Vector:=box.value.RowVariances;
 var deviation:()->Vector:=box.value.RowStd;
 var alias:=box.value.Data;
 alias[0,0]:=3;
 Writeln(sum(),'|',mean(),'|',variance(),'|',deviation());
 var first:=sum();var second:=sum();first[0]:=99;
 Writeln(second,'|',box.value);
 var make:()->Vector:=box.value.ColumnVariances;
 box.value:=new Matrix(1,1);
 Writeln(make(),'|',box.value.ColumnVariances);
end.
