uses LinearAlgebraML;
begin
 var value:=new Matrix(1,2);value[0,0]:=real.NaN;value[0,1]:=2;Writeln(value.FrobeniusNorm);
 value[0,0]:=real.PositiveInfinity;Writeln(value.FrobeniusNorm);value[0,0]:=real.MaxValue;Writeln(value.FrobeniusNorm);
 var first:=Matrix.Identity(2);var second:=Matrix.Identity(2);var data:=first.Data;var change:real->():=first.AddScaledIdentity;change(real.NaN);Writeln(first,'|',second,'|',Object(first)=Object(second),'|',data[0,0]);
 Writeln(Matrix.OuterProduct(Arr(1,2),Arr(3,4)));
 var empty:=new Vector(0);var full:=new Vector(Arr(1,2));var zeroRows:=Matrix.OuterProduct(empty,full);var zeroColumns:=Matrix.OuterProduct(full,empty);Writeln(zeroRows.RowCount,'|',zeroRows.ColCount,'|',zeroColumns.RowCount,'|',zeroColumns.ColCount);
end.
