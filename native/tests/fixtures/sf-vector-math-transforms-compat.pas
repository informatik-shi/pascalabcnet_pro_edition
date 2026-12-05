uses LinearAlgebraML;
begin
  var values:=new Vector(Arr(-1.0,0.0,1.0,1000.0,real.NaN,real.PositiveInfinity,real.NegativeInfinity));
  Writeln(values.Sqrt);Writeln(values.Exp);Writeln(values.Ln);Writeln(values.Abs);
  Writeln(PABCSystem.Sqrt(-1),'|',PABCSystem.Ln(0),'|',PABCSystem.Exp(1000));
end.
