uses System;
type ClockHolder=class public TickCount:integer:=23;end;
RootHolder=class public Environment:ClockHolder;end;
begin
  var Environment:=new ClockHolder;Writeln(Environment.TickCount);
  var System:=new RootHolder;System.Environment:=new ClockHolder;Writeln(System.Environment.TickCount);
end.
