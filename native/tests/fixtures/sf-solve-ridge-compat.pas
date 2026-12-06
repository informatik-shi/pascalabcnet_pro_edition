uses LinearAlgebraML;
begin
  Vector.DefaultStringFormat:='G17';
  var a:=new Matrix(4,2);a[0,0]:=1;a[0,1]:=2;a[1,0]:=2;a[1,1]:=1;a[2,0]:=3;a[3,1]:=1;
  var b:=new Vector(Arr(1.0,2.0,3.0,4.0));
  foreach var lambda in Arr(0.0,0.5,2.0) do begin
    var x:=SolveRidge(a,b,lambda);var normal:=a.Transpose*a+Matrix.Identity(2)*lambda;
    Writeln(lambda,'|',x,'|',(normal*x-a.Transpose*b).Norm<1e-10);
  end;
  var saved:(Matrix,Vector,real)->Vector:=LinearAlgebraML.SolveRidge;
  var first:=saved(a,b,1);var second:=saved(a,b,1);first[0]:=99;
  Writeln(second,'|',a,'|',b);
  var under:=new Matrix(1,2);under[0,0]:=1;under[0,1]:=2;
  Writeln(SolveRidge(under,new Vector(Arr(3.0)),1));
  Writeln(SolveRidge(new Matrix(0,2),new Vector(0),1));
  Writeln(SolveRidge(new Matrix(2,0),new Vector(2),0));
  Writeln(SolveRidge(new Matrix(0,0),new Vector(0),real.NaN));
  Writeln(SolveRidge(Matrix.Identity(1),new Vector(Arr(3.0)),real.PositiveInfinity));
end.
