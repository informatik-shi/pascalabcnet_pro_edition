uses LinearAlgebraML;
function UserDefault(value:integer:=7):integer:=value;
begin
  Vector.DefaultStringFormat:='G17';
  var a:=Matrix.Identity(2);var b:=new Vector(Arr(2.0,3.0));
  Writeln(UserDefault(),'|',SolveRidge(a,b),'|',LinearAlgebraML.SolveRidge(a,b));
  var saved:(Matrix,Vector,real)->Vector:=SolveRidge;Writeln(saved(a,b,0));
  Writeln(SolveRidge(new Matrix(0,0),new Vector(0)));
end.
