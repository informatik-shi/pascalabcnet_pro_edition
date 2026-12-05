program SFProjectionStateReference;
uses SF;
var calls:integer;
type Entry=record
  Value:integer;
  function Next:integer;
  begin Inc(Value);Result:=Value;end;
end;
begin
  var a:=Arr(1,2,3);var saved:=a;var threshold:=1;var q:=a.Wh(x->x>threshold).Sel((x,i)->x+i);
  a:=Arr(99);saved[1]:=5;Writeln(q.JtS(','));threshold:=2;Writeln(q.JtS(','));
  var first:Entry;first.Value:=7;var entries:=Arr(first);var projected:=entries.Sel(x->x.Next);Writeln(projected.JtS,'|',entries[0].Value);
  var fixedValues:array[2..4] of integer;fixedValues[2]:=2;fixedValues[3]:=1;fixedValues[4]:=3;Writeln(fixedValues.Sel((x,i)->x+i).JtS(','));
  var limited:string[4]:='abca';Writeln(limited.Wh(c->c='a').JtS);
  var pairs:=Arr(1,2).SelM(x->Arr(x,x+10));Writeln(pairs.JtS(','));Writeln(pairs.JtS(','));
end.