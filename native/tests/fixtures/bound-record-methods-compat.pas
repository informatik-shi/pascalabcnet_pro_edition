program BoundRecordMethods;
type Counter=record
 public n:integer;
 function Step(delta:integer):integer;
 begin n+=delta;Result:=n;end;
 procedure Exchange(var value:integer);
 begin var old:=n;n:=value;value:=old;end;
 function Total(params values:array of integer):integer;
 begin foreach var value in values do n+=value;Result:=n;end;
end;
function MakeCounter(value:integer):Counter;
begin Write('M');Result.n:=value;end;
begin
 var r:Counter;r.n:=10;
 var step:integer->integer:=r.Step;
 r.n:=100;Writeln(step(2),'|',step(3),'|',r.n);
 var other:=step;Writeln(other(1),'|',step(1));
 var exchange:procedure(var value:integer):=r.Exchange;
 var number:=3;exchange(number);Writeln(number,'|',r.n);exchange(number);Writeln(number,'|',r.n);
 var total:function(params values:array of integer):integer:=r.Total;
 Writeln(total(1,2),'|',total(4),'|',r.n);
 var temporary:integer->integer:=MakeCounter(20).Step;
 Writeln('|',temporary(1),'|',temporary(2));
end.
