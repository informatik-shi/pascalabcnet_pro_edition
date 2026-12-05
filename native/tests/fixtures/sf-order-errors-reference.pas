uses SF,System;
type Plain=record value:integer;end;
begin
  try var missing:sequence of integer;var query:=missing.Ord;Writeln('never');except on e:Exception do Writeln('nil:',e.GetType.Name);end;
  try var value:Plain;var items:=Arr(value);var query:=items.Ord;Writeln('created');var all:=query.ToArray;except on e:Exception do Writeln('record:',e.GetType.Name);end;
  var value:Plain;var items:=Arr(value);Writeln(items.Ord.Take(0).Count);
end.