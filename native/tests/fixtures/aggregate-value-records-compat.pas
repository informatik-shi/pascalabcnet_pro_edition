program AggregateValueRecordsReference;
uses System;
type Entry=record Value:integer;end;
function Fold(a,b:Entry):Entry;
begin a.Value+=b.Value;Inc(b.Value,100);Result:=a;end;
function Finish(a:Entry):integer;
begin Inc(a.Value);Result:=a.Value;end;
begin
  var a:Entry;var b:Entry;var c:Entry;a.Value:=1;b.Value:=2;c.Value:=3;var values:=Arr(a,b,c);
  var combined:=values.Aggregate(Fold);Writeln(combined.Value,'|',values[0].Value,'|',values[1].Value);
  var seed:Entry;seed.Value:=10;Writeln(values.Aggregate(seed,Fold,Finish),'|',seed.Value);
  var empty:=new Entry[0];Writeln(empty.Aggregate(seed,Fold,Finish),'|',seed.Value);
  var first:string:=nil;var second:string:='a';var text:=Arr(first,second);Writeln(text.Aggregate((x,y)->x+y));
end.