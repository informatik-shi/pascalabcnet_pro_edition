program SFArrayTransformsErrorsReference;
uses SF,System;
begin
  var missing:array of integer;var empty:=new integer[0];var map:integer->integer;var pred:integer->boolean;
  try var b:=missing.Tr(map);except on e:Exception do Writeln('copyBoth:',e.GetType.Name);end;
  try var b:=missing.Tr(x->x);except on e:Exception do Writeln('copyArray:',e.GetType.Name);end;
  try var b:=missing.Filt(pred);except on e:Exception do Writeln('filterBoth:',e.GetType.Name);end;
  try var b:=missing.Filt(x->True);except on e:Exception do Writeln('filterArray:',e.GetType.Name);end;
  try SF.Tr(missing,map);except on e:Exception do Writeln('mutateBoth:',e.GetType.Name);end;
  try SF.Tr(missing,x->x);except on e:Exception do Writeln('mutateArray:',e.GetType.Name);end;
  try SF.Rev(missing);except on e:Exception do Writeln('reverseArray:',e.GetType.Name);end;
  try var q:=missing.Rev;except on e:Exception do Writeln('reverseSequence:',e.GetType.Name);end;
  try var b:=empty.Tr(map);except on e:Exception do Writeln('copyEmpty:',e.GetType.Name);end;
  try var b:=empty.Filt(nil);except on e:Exception do Writeln('filterEmpty:',e.GetType.Name);end;
end.