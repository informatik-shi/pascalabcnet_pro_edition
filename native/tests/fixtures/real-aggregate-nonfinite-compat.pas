program RealAggregateNonfiniteReference;
begin
  var nanValues:=Arr(Double.NaN,1.0);var wide:=Arr(1e308,1e308);
  Writeln(Double.IsNaN(nanValues.Sum),'|',Double.IsNaN(nanValues.Average),'|',Double.IsNaN(nanValues.Product));
  Writeln(Double.IsPositiveInfinity(wide.Sum),'|',Double.IsPositiveInfinity(wide.Average),'|',Double.IsPositiveInfinity(wide.Product));
  var partialValues:=wide.PartialSum.ToArray;Writeln(Double.IsPositiveInfinity(partialValues[1]));
  var finite:=Arr(1.5,2.5);Writeln(finite.Sum,'|',finite.Average,'|',finite.Product,'|',finite.PartialSum.ToArray);
end.