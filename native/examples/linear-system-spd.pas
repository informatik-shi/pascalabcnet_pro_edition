uses LinearAlgebraML;
begin
  var a:=new Matrix(2,2);
  a[0,0]:=4;a[0,1]:=1;
  a[1,0]:=1;a[1,1]:=3;
  var b:=new Vector(Arr(1.0,2.0));
  var x:=SolveSPD(a,b);
  Writeln('Решение: ',x);
  Writeln('Проверка A*x=b: ',(a*x-b).Norm<1e-12);
end.
