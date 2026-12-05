uses LinearAlgebraML;
function Sqrt(x:real):real:=42;
begin
  var values:=new Vector(Arr(1,4,9));var root:()->Vector:=values.Sqrt;
  var exponential:()->Vector:=values.Exp;var logarithm:()->Vector:=values.Ln;var absolute:()->Vector:=values.Abs;
  Writeln(root(),'|',values.Apply(Sqrt));
  Writeln(exponential(),'|',logarithm(),'|',absolute());
  root()[0]:=99;Writeln(values);
  var empty:=new Vector(0);Writeln(empty.Sqrt,'|',empty.Exp,'|',empty.Ln,'|',empty.Abs);
end.
