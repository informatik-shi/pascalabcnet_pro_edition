program RecordPropertyReplacement;
uses System;
type Probe=record
 public n:integer;
 function ReadNext:integer;
 property Next:integer read ReadNext;
 property Echo:integer read n;
end;
procedure Replace(var target:Probe);
begin var replacement:Probe;replacement.n:=target.n+10;target:=replacement;end;
function Probe.ReadNext:integer;
begin Replace(Self);Result:=n;end;
begin
 var item:Probe;item.n:=1;Writeln(item,'|',item.n);
 var boxed:Object:=item;Writeln(boxed,'|',item.n);Writeln(boxed,'|',item.n);
end.
