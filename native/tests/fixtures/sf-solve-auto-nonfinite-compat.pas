uses LinearAlgebraML;
begin
  Vector.DefaultStringFormat:='G17';
  var infinite:=new Matrix(1,1);infinite[0,0]:=real.PositiveInfinity;
  Writeln('positive-infinity|',SolveAuto(infinite,new Vector(Arr(3.0))));
  Writeln('nan-rhs|',SolveAuto(Matrix.Identity(1),new Vector(Arr(real.NaN))));
  Writeln('infinite-rhs|',SolveAuto(Matrix.Identity(1),new Vector(Arr(real.PositiveInfinity))));
  foreach var lower in Arr(0.0,1.0,-1.0) do begin
    var a:=new Matrix(2,2);a[0,0]:=4;a[1,1]:=9;a[0,1]:=real.NaN;a[1,0]:=lower;
    Writeln('nan-upper|',SolveAuto(a,new Vector(Arr(1.0,2.0))));
  end;
  var near:=Matrix.Identity(2);near[0,1]:=1e-12;Writeln('tolerance|',SolveAuto(near,new Vector(Arr(2.0,3.0))));
end.
