uses LinearAlgebraML;
begin
  var values:=Arr(-0.0,0.0,0.9999999,1.005,1.015,2.675,-1.005,-1.015,1e-6,9.999999e-7,999999999999.0,1e12,real.NaN,real.PositiveInfinity,real.NegativeInfinity);
  Writeln(new Vector(values));
  Vector.DefaultStringFormat:='G4';Writeln(new Vector(values));
end.
