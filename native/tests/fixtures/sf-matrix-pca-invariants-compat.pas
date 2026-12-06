uses LinearAlgebraML;
type PcaResult=(Matrix,Vector);
function Analyse(value:Matrix;k:integer):PcaResult:=value.PCA(k);
begin
 Vector.DefaultStringFormat:='G17';
 var value:=new Matrix(5,3);
 value[0,0]:=2;value[0,2]:=1;value[1,1]:=2;value[1,2]:=1;value[2,0]:=3;value[2,1]:=1;value[3,0]:=1;value[3,1]:=3;value[3,2]:=2;value[4,0]:=4;value[4,1]:=-1;value[4,2]:=1;
 var result:=Analyse(value,3);Writeln(result.Item1,'|',result.Item2);
 Writeln((result.Item1.Transpose*result.Item1-Matrix.Identity(3)).FrobeniusNorm<1e-10);
 var population:=value.ColumnVariances.Sum;Writeln(Abs(result.Item2.Sum-population*5/4)<1e-10);
 Writeln(result.Item2[0]>=result.Item2[1],'|',result.Item2[1]>=result.Item2[2],'|',value);
 var next:=value.PCA(2);Writeln(next.Item1.RowCount,'|',next.Item1.ColCount,'|',next.Item2.Length);
end.
