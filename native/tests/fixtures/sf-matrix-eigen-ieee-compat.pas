uses LinearAlgebraML;
begin
 Vector.DefaultStringFormat:='G17';
 var value:=Matrix.Identity(2);
 value[0,1]:=1;var unbounded:=value.EigenSymmetric(real.PositiveInfinity);Writeln(unbounded.Item1,'|',unbounded.Item2);
 var huge:=new Matrix(2,2);huge[0,0]:=1e308;huge[0,1]:=1e308;huge[1,0]:=1e308;huge[1,1]:=1e308;
 var overflow:=huge.EigenSymmetric;Writeln(overflow.Item1,'|',overflow.Item2);
end.
