program GenericMinErrorsReference;
uses System;
begin
  var missing:array of integer;var missingText:array of string;
  try var r:=Min&<integer>(new integer[0]);except on e:Exception do Writeln('empty:',e.GetType.Name);end;
  try var r:=Min&<string>(new string[0]);except on e:Exception do Writeln('emptyText:',e.GetType.Name);end;
  try var r:=Min&<integer>(missing);except on e:Exception do Writeln('missing:',e.GetType.Name);end;
  try var r:=Min&<string>(missingText);except on e:Exception do Writeln('missingText:',e.GetType.Name);end;
  try var r:=Min&<integer>();except on e:Exception do Writeln('noArgs:',e.GetType.Name);end;
  try Writeln('literalText:',Min&<string>(nil)=nil);except on e:Exception do Writeln('literalText:',e.GetType.Name);end;
end.