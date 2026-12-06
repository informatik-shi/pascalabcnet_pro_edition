uses LinearAlgebraML;
begin
  Vector.DefaultStringFormat:='G17';
  var a:=new Matrix(2,2);a[0,0]:=0;a[0,1]:=2;a[1,0]:=1;a[1,1]:=3;
  var b:=new Vector(Arr(4.0,7.0));
  Writeln(Solve(a,b),'|',a,'|',b);
  var saved:(Matrix,Vector)->Vector:=LinearAlgebraML.Solve;
  Writeln(saved(a,b));
  Writeln(Solve(new Matrix(0,0),new Vector(0)));
  var one:=new Matrix(1,1);one[0,0]:=-2;Writeln(Solve(one,new Vector(Arr(6.0))));
  var a3:=new Matrix(3,3);a3[0,0]:=1;a3[0,1]:=2;a3[0,2]:=3;a3[1,0]:=4;a3[1,1]:=5;a3[1,2]:=6;a3[2,0]:=7;a3[2,1]:=8;a3[2,2]:=10;
  var target:=new Vector(Arr(2.0,-1.0,3.0));var rhs:=a3*target;
  var x:=Solve(a3,rhs);Writeln((x-target).Norm<1e-10,'|',(a3*x-rhs).Norm<1e-10);
  var tiny:=new Matrix(1,1);tiny[0,0]:=1e-320;Writeln(Solve(tiny,new Vector(Arr(1e-320))));
  Writeln(Solve(Matrix.Identity(1),new Vector(Arr(real.NaN))));
end.
