uses LinearAlgebraML;
begin
  Vector.DefaultStringFormat:='G17';
  var spd:=new Matrix(2,2);
  spd[0,0]:=4;spd[0,1]:=1;spd[1,0]:=1;spd[1,1]:=3;
  Writeln('SPD: ',SolveAuto(spd,new Vector(Arr(1.0,2.0))));
  var a:=new Matrix(2,2);a[0,1]:=2;a[1,0]:=1;a[1,1]:=3;
  var b:=new Vector(Arr(4.0,7.0));var x:=SolveAuto(a,b);
  Writeln('Общая система: ',x);
  Writeln('Проверка A*x=b: ',(a*x-b).Norm<1e-12);
end.
