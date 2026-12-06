uses LinearAlgebraML;
type Holder=class
  function SolveLeastSquaresQR(a:Matrix;b:Vector):Vector:=b.Clone;
end;
function SolveLeastSquaresQR(a:Matrix;b:Vector):Vector:=b.Clone;
begin
  var a:=new Matrix(1,1);a[0,0]:=4;var b:=new Vector(Arr(8.0));
  Writeln(SolveLeastSquaresQR(a,b),'|',LinearAlgebraML.SolveLeastSquaresQR(a,b));
  var values:=new real[1,1];values[0,0]:=4;
  Writeln(LinearAlgebraML.SolveLeastSquaresQR(values,Arr(12.0)));
  var saved:=LinearAlgebraML.SolveLeastSquaresQR;Writeln(saved(a,b));
  var LinearAlgebraML:=new Holder;
  Writeln(LinearAlgebraML.SolveLeastSquaresQR(a,b));
end.
