program BigIntegerBytesCompatibility;
begin
  foreach var value in new BigInteger[13](0bi,1bi,127bi,128bi,255bi,256bi,-1bi,-128bi,-129bi,-256bi,-32768bi,BigInteger.Parse('123456789012345678901234567890'),BigInteger.Parse('-123456789012345678901234567890')) do begin
    var bytes:=value.ToByteArray;
    foreach var b in bytes do Write(b,' ');Writeln('|',new BigInteger(bytes));
  end;
  Writeln(new BigInteger(new byte[0]));
  Writeln(new BigInteger(new byte[3](255,0,0)));
  Writeln(new BigInteger(new byte[3](255,255,255)));
end.