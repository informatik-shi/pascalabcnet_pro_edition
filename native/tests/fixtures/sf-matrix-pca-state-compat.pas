uses LinearAlgebraML;
type ResultPair=(Matrix,Vector);
begin
 Vector.DefaultStringFormat:='G17';
 var value:=new Matrix(3,1);value[0,0]:=1;value[1,0]:=2;value[2,0]:=4;
 var retained:=value;var saved:integer->ResultPair:=value.PCA;
 value:=new Matrix(2,1);retained[0,0]:=2;
 var first:=saved(1);Writeln(first.Item1,'|',first.Item2,'|',value);
 retained[0,0]:=3;var next:=saved(1);Writeln(next.Item1,'|',next.Item2);
 first.Item1[0,0]:=99;first.Item2[0]:=99;Writeln(next.Item1,'|',next.Item2,'|',retained);
end.