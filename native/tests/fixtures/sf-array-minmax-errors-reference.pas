uses System;
begin
  try var a:=new integer[0];Writeln(a.Min);except on e:Exception do Writeln('empty:',e.GetType.Name);end;
  try var a:array of integer;Writeln(a.Max);except on e:Exception do Writeln('missing:',e.GetType.Name);end;
  try var a:=Arr('abc',string(nil));Writeln(a.Min);except on e:Exception do Writeln('nilString:',e.GetType.Name);end;
end.