program SFCountPredicateReference;
uses SF,System;
var calls:integer;
function Matches(x:integer):boolean;
begin Inc(calls);Result:=x mod 2=0;end;
begin
  var a:=Arr(1,2,2,3,4);Writeln(a.Cnt(Matches),'|',calls);
  var p:integer->boolean:=x->x>2;Writeln(a.Cnt(p));
  var l:=new List<integer>(a);Writeln(l.Cnt(x->x=2));
  var fixedValues:array[2..4] of integer;fixedValues[2]:=1;fixedValues[3]:=2;fixedValues[4]:=3;Writeln(fixedValues.Cnt(x->x>1));
  var text:='abca';Writeln(text.Cnt(c->c='a'));
  Writeln(Range(1,5).Cnt(x->x>3));
  var empty:=new integer[0];Writeln(empty.Cnt(Matches),'|',calls);
end.