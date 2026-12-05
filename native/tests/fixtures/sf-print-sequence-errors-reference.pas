program SFPrintSequenceErrorsReference;
uses SF,System;
begin
  var missing:sequence of integer;var callback:integer->integer;var empty:=new integer[0];
  try var q:=missing.Pr;except on e:Exception do Writeln('pr:',e.GetType.Name);end;
  try var q:=missing.Prln;except on e:Exception do Writeln('prln:',e.GetType.Name);end;
  try missing.PL;except on e:Exception do Writeln('pl:',e.GetType.Name);end;
  try empty.PL(callback);Writeln('empty:ok');except on e:Exception do Writeln('empty:',e.GetType.Name);end;
  try Arr(1).PL(callback);except on e:Exception do Writeln('callback:',e.GetType.Name);end;
  try missing.PL(callback);except on e:Exception do Writeln('both:',e.GetType.Name);end;
  try missing.PL(x->x);except on e:Exception do Writeln('sourceMap:',e.GetType.Name);end;
  try missing.PrintLines(x->x);except on e:Exception do Writeln('standardMap:',e.GetType.Name);end;
  var matrix:array[,] of integer;
  try var q:=matrix.Pr;except on e:Exception do Writeln('matrix:',e.GetType.Name);end;
end.