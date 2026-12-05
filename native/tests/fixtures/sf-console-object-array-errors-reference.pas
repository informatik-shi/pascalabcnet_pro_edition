uses System;
begin
  try var missing:array of Object;Write(missing);except on e:Exception do Writeln('write:',e.GetType.Name);end;
  try var missing:array of Object;Writeln(missing);except on e:Exception do Writeln('writeln:',e.GetType.Name);end;
  try var missing:array of Object;Print(missing);except on e:Exception do Writeln('print:',e.GetType.Name);end;
  try var missing:array of Object;Println(missing);except on e:Exception do Writeln('println:',e.GetType.Name);end;
end.