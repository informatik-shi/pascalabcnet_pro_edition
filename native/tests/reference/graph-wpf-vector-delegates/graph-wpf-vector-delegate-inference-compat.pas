uses GraphWPF;
begin
  var multiply:=Vector.Multiply;var add:=Vector.Add;
  var scaled:=multiply(Vect(3,4),2);var sum:=add(Vect(3,4),Vect(-2,5));
  Writeln(scaled.X,'|',scaled.Y,'|',sum.X,'|',sum.Y);
  var typed:(Vector,real)->Vector:=Vector.Multiply;
  Writeln(multiply.Equals(typed));
Window.Close;
end.
