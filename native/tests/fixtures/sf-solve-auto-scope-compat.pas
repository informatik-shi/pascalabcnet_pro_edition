uses LinearAlgebraML;
type Holder=class
  function SolveAuto(a:Matrix;b:Vector):Vector:=b.Clone;
end;
function SolveAuto(a:Matrix;b:Vector):Vector:=b.Clone;
begin
  var a:=new Matrix(1,1);a[0,0]:=4;var b:=new Vector(Arr(8.0));
  Writeln(SolveAuto(a,b),'|',LinearAlgebraML.SolveAuto(a,b));
  var values:=new real[1,1];values[0,0]:=4;
  Writeln(LinearAlgebraML.SolveAuto(values,Arr(12.0)));
  var saved:=LinearAlgebraML.SolveAuto;Writeln(saved(a,b));
  var LinearAlgebraML:=new Holder;
  Writeln(LinearAlgebraML.SolveAuto(a,b));
end.
