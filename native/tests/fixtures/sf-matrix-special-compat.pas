uses LinearAlgebraML;
type Table=Matrix;
begin
 var identity:=Matrix.Identity(3);Writeln(identity);var make:integer->Table:=Table.Identity;Writeln(make(0).RowCount,'|',make(0).ColCount);
 var first:=new Vector(Arr(1,2));var second:=new Vector(Arr(3,4,5));var outer:=Matrix.OuterProduct(first,second);Writeln(outer);
 first[0]:=99;second[0]:=99;Writeln(outer);var pair:(Vector,Vector)->Matrix:=LinearAlgebraML.Matrix.OuterProduct;Writeln(pair(new Vector(0),second).RowCount);
 var value:=new Matrix(1,2);value[0,0]:=3;value[0,1]:=4;var norm:()->real:=value.FrobeniusNorm;Writeln(value.FrobeniusNorm,'|',norm());
 var copy:=identity.Clone;copy.AddScaledIdentity(2);Writeln(identity,'|',copy);
 var empty:=new Matrix(2,0);Writeln(empty.FrobeniusNorm);var squareEmpty:=new Matrix(0,0);squareEmpty.AddScaledIdentity(real.NaN);Writeln(squareEmpty);
end.
