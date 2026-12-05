program IndexBuiltinRecordsReference;
uses SF,System;
begin
  var dates:=Arr(new DateTime(2020,1,1),new DateTime(2019,1,1));Writeln(dates.IMin,'|',dates.IMax);
  var decimals:=Arr(Decimal(3),Decimal(1));Writeln(decimals.IMin,'|',decimals.IMax);
  var bigValues:=Arr(1bi shl 100,1bi shl 101);Writeln(bigValues.IMin,'|',bigValues.IMax);
  var spans:=Arr(new TimeSpan(int64(1)),new TimeSpan(int64(2)));Writeln(spans.IMin,'|',spans.IMax);
  var guids:=Arr(new Guid('00000000-0000-0000-0000-000000000001'),new Guid('00000000-0000-0000-0000-000000000002'));Writeln(guids.IMin,'|',guids.IMax);
  var offsets:=Arr(new DateTimeOffset(new DateTime(2020,1,1),TimeSpan.Zero),new DateTimeOffset(new DateTime(2019,1,1),TimeSpan.Zero));Writeln(offsets.IMin,'|',offsets.IMax);
end.