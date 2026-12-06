uses LinearAlgebraML;
type Holder=class
  function SolveRidge(a:Matrix;b:Vector;lambda:real):Vector:=b.Clone;
end;
function SolveRidge(a:Matrix;b:Vector;lambda:real):Vector:=b.Clone;
begin
  var a:=new Matrix(1,1);a[0,0]:=4;var b:=new Vector(Arr(8.0));
  Writeln(SolveRidge(a,b,0),'|',LinearAlgebraML.SolveRidge(a,b,0));
  var values:=new real[1,1];values[0,0]:=4;
  Writeln(LinearAlgebraML.SolveRidge(values,Arr(12.0),0));
  var saved:=LinearAlgebraML.SolveRidge;Writeln(saved(a,b,1));
  var LinearAlgebraML:=new Holder;Writeln(LinearAlgebraML.SolveRidge(a,b,0));
end.
