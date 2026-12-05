begin
  var zero:=0.0;var negative:real:=-zero;
  Writeln(System.BitConverter.DoubleToInt64Bits(negative*1.0));
  Writeln(System.BitConverter.DoubleToInt64Bits(negative/1.0));
  Writeln(System.BitConverter.DoubleToInt64Bits(negative+negative));
  Writeln(System.BitConverter.DoubleToInt64Bits(negative+zero));
end.
