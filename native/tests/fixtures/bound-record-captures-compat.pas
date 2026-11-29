program BoundRecordCaptures;
type Counter=record
 public n:integer;
 shared:array of integer;
 function Step(delta:integer):integer;
 begin n+=delta;shared[0]+=delta;Result:=n;end;
 function Step(text:string):integer;
 begin n+=text.Length;Result:=n;end;
end;
function Escape(value:integer):integer->integer;
begin var local:Counter;local.n:=value;local.shared:=Arr(0);Result:=local.Step;end;
begin
 var r:Counter;r.n:=1;r.shared:=Arr(5);
 var first:integer->integer:=r.Step;
 var second:integer->integer:=r.Step;
 var text:string->integer:=r.Step;
 Writeln(first(2),'|',second(3),'|',first(4),'|',text('abc'),'|',r.n,'|',r.shared[0]);
 var escaped:=Escape(20);Writeln(escaped(1),'|',escaped(2));
 var escapedOther:=Escape(30);Writeln(escapedOther(1),'|',escaped(1));
 var data:=Arr(1,2);Writeln(data.Select(first).JoinToString('|'),'|',r.n,'|',r.shared[0]);
end.
