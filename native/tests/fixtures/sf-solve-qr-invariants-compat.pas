uses LinearAlgebraML;
begin
  Vector.DefaultStringFormat:='G17';
  for var n:=1 to 5 do begin
    var a:=new Matrix(n+2,n);
    for var i:=0 to n+1 do for var j:=0 to n-1 do a[i,j]:=if i=j then n+3 else (i+j+1)/7;
    var target:=new Vector(n);for var i:=0 to n-1 do target[i]:=i-2;
    var rhs:=a*target;var result:=SolveLeastSquaresQR(a,rhs);
    Writeln(n,'|',result,'|',(result-target).Norm<1e-10,'|',(a.Transpose*(a*result-rhs)).Norm<1e-9);
    result[0]:=99;Writeln((a*target-rhs).Norm<1e-10);
  end;
end.
