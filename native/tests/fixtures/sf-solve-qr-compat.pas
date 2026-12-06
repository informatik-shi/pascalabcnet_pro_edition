uses LinearAlgebraML;
begin
  Vector.DefaultStringFormat:='G17';
  var a:=new Matrix(4,2);a[0,0]:=1;a[0,1]:=2;a[1,0]:=2;a[1,1]:=1;a[2,0]:=3;a[3,1]:=1;
  var b:=new Vector(Arr(1.0,2.0,3.0,4.0));var x:=SolveLeastSquaresQR(a,b);
  Writeln(x,'|',(a.Transpose*(a*x-b)).Norm<1e-10,'|',a,'|',b);
  var saved:(Matrix,Vector)->Vector:=LinearAlgebraML.SolveLeastSquaresQR;
  x[0]:=99;Writeln(saved(a,b));
  var square:=new Matrix(2,2);square[0,1]:=2;square[1,0]:=1;square[1,1]:=3;
  Writeln(SolveLeastSquaresQR(square,new Vector(Arr(4.0,7.0))));
  Writeln(SolveLeastSquaresQR(new Matrix(0,0),new Vector(0)));
  Writeln(SolveLeastSquaresQR(new Matrix(2,0),new Vector(2)));
end.
