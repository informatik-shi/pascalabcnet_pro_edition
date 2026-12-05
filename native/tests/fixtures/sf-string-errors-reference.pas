program SFStringErrorsReference;
uses SF;
begin
  var missing:string:=nil;var invalid:='bad';
  try Writeln(missing.ToI);except on e:Exception do Writeln('ToI:',e.GetType.Name);end;
  try Writeln(missing.ToR);except on e:Exception do Writeln('ToR:',e.GetType.Name);end;
  try Writeln(missing.ToW);except on e:Exception do Writeln('ToW:',e.GetType.Name);end;
  try Writeln(missing.ToIs);except on e:Exception do Writeln('ToIs:',e.GetType.Name);end;
  try Writeln(missing.ToRs);except on e:Exception do Writeln('ToRs:',e.GetType.Name);end;
  try Writeln(missing.Len);except on e:Exception do Writeln('Len:',e.GetType.Name);end;
  try Writeln(invalid.ToI);except on e:Exception do Writeln('badI:',e.GetType.Name);end;
  try Writeln(invalid.ToR);except on e:Exception do Writeln('badR:',e.GetType.Name);end;
  var empty:array of integer;
  try Writeln(empty.Len);except on e:Exception do Writeln('arrayLen:',e.GetType.Name);end;
end.