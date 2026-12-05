program AggregateOverloadsReference;
uses System;
var calls,results:integer;
function Sum(acc,x:integer):integer;
begin Inc(calls);Result:=acc+x;end;
function Finish(acc:integer):string;
begin Inc(results);Result:='total='+acc;end;
begin
  var a:=Arr(1,2,3);Writeln(a.Aggregate(Sum),'|',calls);
  Writeln(a.Aggregate(10,Sum,Finish),'|',calls,'|',results);
  var empty:=new integer[0];Writeln(empty.Aggregate(7,Sum,Finish),'|',calls,'|',results);
  Writeln(Arr(9).Aggregate(Sum),'|',calls);
end.