program SFPrintMapErrorsReference;
uses SF,System;
function Source:sequence of integer;begin Write('S');Result:=nil;end;
function Factory:integer->integer;begin Write('F');Result:=nil;end;
begin
  try Source.PL(Factory);except on e:Exception do Writeln('|PL:',e.GetType.Name);end;
  try Source.PrintLines(Factory);except on e:Exception do Writeln('|standard:',e.GetType.Name);end;
end.