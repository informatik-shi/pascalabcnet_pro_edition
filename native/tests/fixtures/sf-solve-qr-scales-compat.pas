uses LinearAlgebraML;
begin
  Vector.DefaultStringFormat:='G17';
  foreach var scale in Arr(5e-15,1e-14,1e-10,1e-7,5e-7,1e-6,1.0,1e150,1e200) do begin
    var a:=new Matrix(1,1);a[0,0]:=scale;
    Writeln(scale,'|',SolveLeastSquaresQR(a,new Vector(Arr(scale))));
  end;
  Writeln('nan-rhs|',SolveLeastSquaresQR(Matrix.Identity(1),new Vector(Arr(real.NaN))));
  var a:=Matrix.Identity(1);a[0,0]:=real.NaN;Writeln('nan-a|',SolveLeastSquaresQR(a,new Vector(Arr(1.0))));
  a[0,0]:=real.PositiveInfinity;Writeln('inf-a|',SolveLeastSquaresQR(a,new Vector(Arr(1.0))));
end.
