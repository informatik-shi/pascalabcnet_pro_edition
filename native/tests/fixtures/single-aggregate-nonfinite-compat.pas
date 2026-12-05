program SingleAggregateNonfiniteReference;
begin
  var values:=Arr(Single.MaxValue,Single.MaxValue);
  var sum:=values.Sum;var average:=values.Average;
  Writeln(sum.GetType.Name,'|',average.GetType.Name);
  Writeln(Single.IsPositiveInfinity(sum),'|',Single.IsPositiveInfinity(average),'|',average=Single.MaxValue);
  var nanValues:=Arr(Single.NaN,single(1));Writeln(Single.IsNaN(nanValues.Sum),'|',Single.IsNaN(nanValues.Average));
end.