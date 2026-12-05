begin
  foreach var value in Arr(-1.0,-0.0,0.0,1.0,1000.0,real.NaN,real.PositiveInfinity,real.NegativeInfinity) do
    Writeln(value,'|',Sqrt(value),'|',Exp(value),'|',Ln(value),'|',Abs(value));
  var root:real->real:=PABCSystem.Sqrt;var power:real->real:=PABCSystem.Exp;
  var logarithm:real->real:=PABCSystem.Ln;var magnitude:real->real:=PABCSystem.Abs;
  Writeln(root(-1),'|',power(1000),'|',logarithm(0),'|',magnitude(real.NaN));
end.
