program DefaultNaNParsing;
begin
  Writeln(single.Parse(' NaN ').ToString);
  var small:single:=1;Writeln(TryStrToSingle('NaN',small),'|',small.ToString);
  var wide:real:=1;Writeln(TryStrToReal('NaN',wide),'|',wide.ToString);
  small:=1;Writeln(single.TryParse('NaN',small),'|',small.ToString);
  Writeln(TryStrToSingle('nan',small),'|',small.ToString);
  Writeln(TryStrToReal('+NaN',wide),'|',wide.ToString);
end.