program SFConversionErrorsReference;
uses SF;
begin
  var values:array of integer;
  try var r:=values.ToA;Writeln('created');except on e:Exception do Writeln('ToA:',e.GetType.Name);end;
  try var r:=values.ToL;Writeln('created');except on e:Exception do Writeln('ToL:',e.GetType.Name);end;
  try var r:=values.ToHS;Writeln('created');except on e:Exception do Writeln('ToHS:',e.GetType.Name);end;
  try var r:=values.ToSS;Writeln('created');except on e:Exception do Writeln('ToSS:',e.GetType.Name);end;
  try var r:=values.Dst;Writeln('created');except on e:Exception do Writeln('Dst:',e.GetType.Name);end;
end.