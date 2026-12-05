program GenericMinErrorsReference;
uses System;
begin
  var missing:array of integer;var missingText:array of string;
  try var r:=Max&<integer>(new integer[0]);except on e:Exception do Writeln('empty:',e.GetType.Name);end;
  try var r:=Max&<string>(new string[0]);except on e:Exception do Writeln('emptyText:',e.GetType.Name);end;
  try var r:=Max&<integer>(missing);except on e:Exception do Writeln('missing:',e.GetType.Name);end;
  try var r:=Max&<string>(missingText);except on e:Exception do Writeln('missingText:',e.GetType.Name);end;
  try var r:=Max&<integer>();except on e:Exception do Writeln('noArgs:',e.GetType.Name);end;
  try Writeln('literalText:',Max&<string>(nil)=nil);except on e:Exception do Writeln('literalText:',e.GetType.Name);end;
end.