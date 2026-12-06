uses LinearAlgebraML;
begin
  Vector.DefaultStringFormat:='G17';
  var a:=new Matrix(3,2);
  a[0,0]:=1;a[0,1]:=1;
  a[1,0]:=1;a[1,1]:=2;
  a[2,0]:=1;a[2,1]:=3;
  var b:=new Vector(Arr(2.0,3.0,5.0));
  var lambda:=0.5;
  var x:=SolveRidge(a,b,lambda);
  var normal:=a.Transpose*a+Matrix.Identity(2)*lambda;
  Writeln('Коэффициенты: ',x);
  Writeln('Проверка нормальной системы: ',(normal*x-a.Transpose*b).Norm<1e-10);
end.
