program SFAverageErrorsReference;
uses SF;
begin
  var missing:array of integer;var missingReal:array of real;
  try var r:=missing.Av;except on e:Exception do Writeln('nilI:',e.GetType.Name);end;
  try var r:=missingReal.Av;except on e:Exception do Writeln('nilR:',e.GetType.Name);end;
  var empty:=new integer[0];var emptyReal:=new real[0];
  try var r:=empty.Av;except on e:Exception do Writeln('emptyI:',e.GetType.Name);end;
  try var r:=emptyReal.Av;except on e:Exception do Writeln('emptyR:',e.GetType.Name);end;
end.