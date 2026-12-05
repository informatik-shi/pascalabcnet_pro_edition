program AggregateOverloadsErrorsReference;
uses System;
function Sum(acc,x:integer):integer:=acc+x;
function Finish(acc:integer):string:='total='+acc;
begin
  var a:=Arr(1,2);var empty:=new integer[0];var missing:array of integer;var func:(integer,integer)->integer;var selector:integer->string;
  try var r:=empty.Aggregate(Sum);except on e:Exception do Writeln('empty:',e.GetType.Name);end;
  try var r:=a.Aggregate(func);except on e:Exception do Writeln('function:',e.GetType.Name);end;
  try var r:=empty.Aggregate(nil);except on e:Exception do Writeln('emptyFunction:',e.GetType.Name);end;
  try var r:=a.Aggregate(0,func,Finish);except on e:Exception do Writeln('seededFunction:',e.GetType.Name);end;
  try var r:=a.Aggregate(0,Sum,selector);except on e:Exception do Writeln('selector:',e.GetType.Name);end;
  try var r:=missing.Aggregate(0,func,selector);except on e:Exception do Writeln('source:',e.GetType.Name);end;
  try var r:=empty.Aggregate(0,Sum,selector);except on e:Exception do Writeln('emptySelector:',e.GetType.Name);end;
end.