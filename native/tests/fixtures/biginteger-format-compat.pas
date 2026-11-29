program BigIntegerFormatCompatibility;
begin
  foreach var value in new BigInteger[12](0bi,7bi,8bi,127bi,128bi,255bi,-1bi,-8bi,-9bi,-128bi,-129bi,BigInteger.Parse('123456789012345678901234567890')) do
    foreach var patternText in new string[8]('G','D','D5','G5','R','R5','X','x8') do
      Writeln(value.ToString(patternText));
  var formatInfo:=NumberFormat('::','_');formatInfo.NegativeSign:='minus';
  Writeln((-129bi).ToString('D5',formatInfo));
  Writeln(Format('{0:X}|{1:D5}',128bi,-129bi));
end.
