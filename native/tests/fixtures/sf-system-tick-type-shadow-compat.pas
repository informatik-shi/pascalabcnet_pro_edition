uses System;
type Environment=class
public static property TickCount:integer read 17;
end;
begin
  Writeln(Environment.TickCount);var first:=System.Environment.TickCount;var last:=System.Environment.TickCount;
  Writeln(((Int64(last)-Int64(first)+4294967296) mod 4294967296)<10000);
end.
