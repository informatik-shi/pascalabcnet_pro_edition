program SafeFormatNumbersCompatibility;
begin
  foreach var value in new Object[5](42,12.5,StrToReal('NaN'),StrToReal('Infinity'),StrToReal('-Infinity')) do
    foreach var specifier in new string[4]('D2','Q2','F2','G') do begin
      var patternText:='[{0:'+specifier+'}]';
      Writeln(FormatSafe(patternText,new Object[1](value)));
    end;
end.
