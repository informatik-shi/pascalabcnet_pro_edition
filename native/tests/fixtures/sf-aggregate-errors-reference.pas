program SFAggregateErrorsReference;
uses SF,System;
begin
  var missing:array of integer;var empty:=new integer[0];var func:(integer,integer)->integer;
  try var r:=missing.Agr(7,(acc,x)->acc+x);except on e:Exception do Writeln('source:',e.GetType.Name);end;
  try var r:=Arr(1).Agr(7,func);except on e:Exception do Writeln('function:',e.GetType.Name);end;
  try var r:=empty.Agr(7,func);except on e:Exception do Writeln('emptyFunction:',e.GetType.Name);end;
  try var r:=missing.Agr(7,func);except on e:Exception do Writeln('both:',e.GetType.Name);end;
  var text:(string,integer)->string:=(acc,x)->acc+x;
  Writeln(empty.Agr(nil,text)=nil);
end.