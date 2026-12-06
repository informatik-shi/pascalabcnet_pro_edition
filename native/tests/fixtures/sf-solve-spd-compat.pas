uses LinearAlgebraML;
begin
  Vector.DefaultStringFormat:='G17';
  var a:=new Matrix(2,2);a[0,0]:=4;a[0,1]:=1;a[1,0]:=1;a[1,1]:=3;
  var b:=new Vector(Arr(1.0,2.0));
  var x:=SolveSPD(a,b);Writeln(x,'|',a,'|',b);
  var saved:(Matrix,Vector)->Vector:=LinearAlgebraML.SolveSPD;
  x[0]:=99;Writeln(saved(a,b));
  var one:=new Matrix(1,1);one[0,0]:=4;Writeln(SolveSPD(one,new Vector(Arr(8.0))));
  Writeln(SolveSPD(new Matrix(0,0),new Vector(0)));
  var diag:=new Matrix(3,3);diag[0,0]:=1;diag[1,1]:=4;diag[2,2]:=9;
  Writeln(LinearAlgebraML.SolveSPD(diag,new Vector(Arr(2.0,12.0,36.0))));
  var lower:=new Matrix(3,3);lower[0,0]:=2;lower[1,0]:=1;lower[1,1]:=3;lower[2,0]:=-1;lower[2,1]:=2;lower[2,2]:=4;
  var spd:=lower*lower.Transpose;var target:=new Vector(Arr(1.0,-2.0,3.0));var rhs:=spd*target;
  var result:=SolveSPD(spd,rhs);Writeln(result,'|',(spd*result-rhs).Norm<1e-10);
end.
