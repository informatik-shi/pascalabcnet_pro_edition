uses LinearAlgebraML;
begin
  var a:=new Matrix(2,2);
  a[0,0]:=0;a[0,1]:=2;
  a[1,0]:=1;a[1,1]:=3;
  var b:=new Vector(Arr(4.0,7.0));
  var x:=Solve(a,b);
  Writeln('Решение: ',x);
  Writeln('Проверка A*x=b: ',(a*x-b).Norm<1e-12);
end.
