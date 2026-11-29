program BigIntegerDecimalFormats;
begin
  var f:=NumberFormat('::','_');f.NumberGroupSizes:=new integer[3](3,2,0);f.NegativeSign:='minus';f.PositiveSign:='plus';
  foreach var value in new BigInteger[8](0bi,1bi,-1bi,12345bi,-12345bi,99995bi,BigInteger.Parse('123456789012345678901234567890'),BigInteger.Parse('-999999999999999999999999999999')) do
    foreach var patternText in new string[9]('F','F0','F3','N','N0','N3','E','E2','e0') do
      Writeln(value.ToString(patternText),'|',value.ToString(patternText,f));
  for var patternValue:=0 to 4 do begin
    f.NumberNegativePattern:=patternValue;
    Writeln((-12345bi).ToString('N2',f),'|',(-12345bi).ToString('F2',f));
  end;
  Writeln(Format('{0:N2}|{1:E2}|{2:F3}',12345bi,-99995bi,7bi));
  var builder:=new StringBuilder;
  builder.AppendFormat(f,'{0:N2}|{1:e2}',-12345bi,-99995bi);Writeln(builder.ToString);
end.