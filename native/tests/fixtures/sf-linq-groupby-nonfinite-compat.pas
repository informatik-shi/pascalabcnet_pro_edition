uses SF,System.Linq;
begin
  var values:=Arr(real.NaN,0.0,-0.0,real.NaN,real.PositiveInfinity,real.NegativeInfinity,0.0);
  foreach var entry in values.GroupBy(value->value) do Writeln(entry.Key,'|',entry.Count);
end.