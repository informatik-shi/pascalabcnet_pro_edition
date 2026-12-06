uses LinearAlgebraML;
type Holder=class
  function SolveSPD(a:Matrix;b:Vector):Vector:=b.Clone;
end;
function SolveSPD(a:Matrix;b:Vector):Vector:=b.Clone;
begin
  var a:=new Matrix(1,1);a[0,0]:=4;var b:=new Vector(Arr(8.0));
  Writeln(SolveSPD(a,b),'|',LinearAlgebraML.SolveSPD(a,b));
  var values:=new real[1,1];values[0,0]:=4;
  Writeln(LinearAlgebraML.SolveSPD(values,Arr(12.0)));
  var saved:=LinearAlgebraML.SolveSPD;Writeln(saved(a,b));
  var LinearAlgebraML:=new Holder;
  Writeln(LinearAlgebraML.SolveSPD(a,b));
end.
