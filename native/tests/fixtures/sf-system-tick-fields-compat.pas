type CounterSnapshot=class public ticks:=System.Environment.TickCount;end;
begin
  var sample:=new CounterSnapshot;var now:=System.Environment.TickCount;
  Writeln(TypeToTypeName(sample.ticks.GetType),'|',((Int64(now)-Int64(sample.ticks)+4294967296) mod 4294967296)<10000);
end.
