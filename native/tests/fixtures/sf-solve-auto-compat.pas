uses LinearAlgebraML;
begin
  Vector.DefaultStringFormat:='G17';
  var a:=new Matrix(2,2);a[0,0]:=4;a[0,1]:=1;a[1,0]:=1;a[1,1]:=3;
  var b:=new Vector(Arr(1.0,2.0));Writeln('spd|',SolveAuto(a,b));
  var general:=new Matrix(2,2);general[0,1]:=2;general[1,0]:=1;general[1,1]:=3;
  Writeln('general|',SolveAuto(general,new Vector(Arr(4.0,7.0))));
  var indefinite:=new Matrix(2,2);indefinite[0,1]:=1;indefinite[1,0]:=1;
  Writeln('indefinite|',SolveAuto(indefinite,new Vector(Arr(2.0,3.0))));
  var negative:=Matrix.Identity(2);negative[0,0]:=-2;negative[1,1]:=-3;
  Writeln('negative|',SolveAuto(negative,new Vector(Arr(4.0,9.0))));
  var saved:(Matrix,Vector)->Vector:=LinearAlgebraML.SolveAuto;var first:=saved(a,b);first[0]:=99;
  Writeln('independent|',saved(a,b),'|',a,'|',b);
  Writeln('empty|',SolveAuto(new Matrix(0,0),new Vector(0)));
end.
