uses LinearAlgebraML;
function Flag(n:integer:=7):integer:=n;
procedure Validate(A:Matrix);
begin
 var result:=A.EigenSymmetric;var n:=result.Item1.Length;var diagonal:=new Matrix(n,n);
 for var i:=0 to n-1 do diagonal[i,i]:=result.Item1[i];
 Writeln((A*result.Item2-result.Item2*diagonal).FrobeniusNorm<1e-10,'|',(result.Item2.Transpose*result.Item2-Matrix.Identity(n)).FrobeniusNorm<1e-10,'|',A);
end;
begin
 var diagonal:=Matrix.Identity(3);diagonal[1,1]:=5;Validate(diagonal);
 var pair:=new Matrix(2,2);pair[0,0]:=2;pair[0,1]:=1;pair[1,0]:=1;pair[1,1]:=2;Validate(pair);
 var third:=new Matrix(3,3);third[0,0]:=4;third[0,1]:=1;third[0,2]:=1;third[1,0]:=1;third[1,1]:=3;third[2,0]:=1;third[2,2]:=2;Validate(third);
 Writeln(Flag());
end.
