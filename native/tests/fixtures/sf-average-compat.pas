program SFAverageValuesReference;
uses SF;
begin
  Writeln(Arr(1,2,3).Av,'|',Arr(MaxInt,MaxInt).Av);
  Writeln(Arr(1.5,2.5).Av);
  Writeln(Double.IsNaN(Arr(Double.NaN,1.0).Av));
  Writeln(Double.IsPositiveInfinity(Arr(Double.PositiveInfinity,1.0).Av));
  Writeln(Double.IsNaN(Arr(Double.PositiveInfinity,Double.NegativeInfinity).Av));
  Writeln(Double.IsPositiveInfinity(Arr(1e308,1e308).Av));
end.