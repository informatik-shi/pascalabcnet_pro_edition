uses LinearAlgebraML;
begin
  Vector.DefaultStringFormat:='G17';
  foreach var scale in Arr(1e-150,1.0,1e150,1e200) do begin
    var a:=new Matrix(1,1);a[0,0]:=scale;
    Writeln('scale|',SolveRidge(a,new Vector(Arr(scale)),0));
  end;
  Writeln('nan-rhs|',SolveRidge(Matrix.Identity(1),new Vector(Arr(real.NaN)),1));
  Writeln('zero-inf-rhs|',SolveRidge(new Matrix(1,1),new Vector(Arr(real.PositiveInfinity)),1));
  Writeln('tiny-lambda|',SolveRidge(new Matrix(0,2),new Vector(0),1e-300));
  for var n:=1 to 5 do begin
    var a:=new Matrix(n+2,n);
    for var i:=0 to n+1 do for var j:=0 to n-1 do a[i,j]:=if i=j then n+2 else (i+j+1)/7;
    var b:=new Vector(n+2);for var i:=0 to n+1 do b[i]:=i-2;
    var x:=SolveRidge(a,b,0.5);var normal:=a.Transpose*a+Matrix.Identity(n)*0.5;
    Writeln(n,'|',x,'|',(normal*x-a.Transpose*b).Norm<1e-9);
  end;
end.
