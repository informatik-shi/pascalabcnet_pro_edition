program SFProjectionErrorsReference;
uses SF,System;
begin
  var a:=Arr(1,2);var missing:array of integer;var map:integer->integer;var pred:integer->boolean;var flat:integer->sequence of integer;
  try var q:=a.Sel(map);except on e:Exception do Writeln('selector:',e.GetType.Name);end;
  try var q:=a.Wh(pred);except on e:Exception do Writeln('predicate:',e.GetType.Name);end;
  try var q:=a.SelM(flat);except on e:Exception do Writeln('flatten:',e.GetType.Name);end;
  try var q:=missing.Sel(x->x);except on e:Exception do Writeln('source:',e.GetType.Name);end;
  try var q:=missing.Wh(pred);except on e:Exception do Writeln('both:',e.GetType.Name);end;
  var empty:=new integer[0];try var q:=empty.Sel(map);except on e:Exception do Writeln('empty:',e.GetType.Name);end;
end.