uses SF,System;
begin
  var bools:=(False,True);Writeln(bools.Min,'|',bools.Max);
  var bigs:=(BigInteger(3),BigInteger(1));Writeln(bigs.Min,'|',bigs.Max);
  var bytes:=(byte(3),byte(1));Writeln(bytes.Min,'|',bytes.Max,'|',TypeName(bytes.Min));
  var words:=(longword(3),longword(1));Writeln(words.Min,'|',words.Max,'|',TypeName(words.Max));
  var unsigneds:=(UInt64.MaxValue,UInt64(1));Writeln(unsigneds.Min,'|',unsigneds.Max);
  var decimals:=(Decimal(3),Decimal(1));Writeln(decimals.Min,'|',decimals.Max);
  var dates:=(new DateTime(2020,1,3),new DateTime(2020,1,1));Writeln(dates.Min.Day,'|',dates.Max.Day);
  var mixed:=(1,2.0);Writeln(mixed.Min&<real>,'|',TypeName(mixed.Max&<real>));
  var numbers:=(1,2);Writeln(numbers.Min&<byte>,'|',TypeName(numbers.Max&<byte>));
end.