program SFDefaultErrorsReference;
uses SF,System;
function Source:sequence of integer;begin Write('S');Result:=nil;end;
function Fallback:integer;begin Write('F');Result:=7;end;
begin
  try var q:=Source.DefIfE(Fallback);except on e:Exception do Writeln('|SF:',e.GetType.Name);end;
  try var q:=Source.DefaultIfEmpty(Fallback);except on e:Exception do Writeln('|standard:',e.GetType.Name);end;
  var values:array of integer;
  try var q:=values.DefIfE(7).Take(0);except on e:Exception do Writeln('array:',e.GetType.Name);end;
  var text:string:=nil;
  try var q:=text.DefIfE('x');except on e:Exception do Writeln('text:',e.GetType.Name);end;
end.