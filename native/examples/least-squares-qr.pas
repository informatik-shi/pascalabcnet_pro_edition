uses LinearAlgebraML;
begin
  Vector.DefaultStringFormat:='G17';
  var a:=new Matrix(3,2);
  a[0,0]:=1;a[0,1]:=1;
  a[1,0]:=1;a[1,1]:=2;
  a[2,0]:=1;a[2,1]:=3;
  var b:=new Vector(Arr(2.0,3.0,5.0));
  var x:=SolveLeastSquaresQR(a,b);
  Writeln('Коэффициенты: ',x);
  Writeln('Проверка нормального уравнения: ',(a.Transpose*(a*x-b)).Norm<1e-10);
end.
