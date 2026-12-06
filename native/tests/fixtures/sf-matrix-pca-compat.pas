uses LinearAlgebraML;
begin
 Vector.DefaultStringFormat:='G17';
 var value:=new Matrix(3,2);value[0,0]:=1;value[0,1]:=2;value[1,0]:=3;value[1,1]:=4;value[2,0]:=5;value[2,1]:=6;
 var first:=value.PCA(2);Writeln(first.Item1,'|',first.Item2);Writeln(value);
 var saved:integer->(Matrix,Vector):=value.PCA;var next:=saved(1);Writeln(next.Item1,'|',next.Item2);
 first.Item1[0,0]:=99;first.Item2[0]:=99;Writeln(value,'|',next.Item1,'|',next.Item2);
 var one:=new Matrix(3,1);one[0,0]:=1;one[1,0]:=2;one[2,0]:=4;var scalar:=one.PCA(1);Writeln(scalar.Item1,'|',scalar.Item2);
 var constant:=new Matrix(2,2);constant[0,0]:=10;constant[0,1]:=20;constant[1,0]:=10;constant[1,1]:=20;var zero:=constant.PCA(2);Writeln(zero.Item1,'|',zero.Item2);
end.
