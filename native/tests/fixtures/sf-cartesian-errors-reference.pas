program SFCartesianErrorsReference;
uses SF,System;
begin
  var a:=Arr(1);var empty:=new integer[0];var missing:sequence of integer;var func:(integer,integer)->integer;
  var q:=a.Cart(empty,func);Writeln('created');
  try var r:=q.Any;except on e:Exception do Writeln('function:',e.GetType.Name);end;
  Writeln(q.Take(0).Count);
  try var r:=missing.Cart(a,func).Any;except on e:Exception do Writeln('first:',e.GetType.Name);end;
  try var r:=empty.Cart(missing).Any;Writeln('empty:',r);except on e:Exception do Writeln('empty:',e.GetType.Name);end;
  try var r:=a.Cart(missing).Any;except on e:Exception do Writeln('second:',e.GetType.Name);end;
  Writeln(a.Cart(nil,(x,y:integer)->x+y).Take(0).Count);
end.