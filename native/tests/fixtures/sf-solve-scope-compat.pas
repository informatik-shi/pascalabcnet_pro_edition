uses LinearAlgebraML;
type Holder=class
  function Solve(a:Matrix;b:Vector):Vector:=b.Clone;
end;
function Solve(a:Matrix;b:Vector):Vector:=b.Clone;
begin
  var a:=new Matrix(1,1);a[0,0]:=4;var b:=new Vector(Arr(8.0));
  Writeln(Solve(a,b),'|',LinearAlgebraML.Solve(a,b));
  var values:=new real[1,1];values[0,0]:=4;
  Writeln(LinearAlgebraML.Solve(values,Arr(12.0)));
  var saved:=LinearAlgebraML.Solve;Writeln(saved(a,b));
  var LinearAlgebraML:=new Holder;
  Writeln(LinearAlgebraML.Solve(a,b));
end.
