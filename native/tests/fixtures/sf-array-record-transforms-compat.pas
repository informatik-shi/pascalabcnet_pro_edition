program SFArrayRecordTransformsReference;
uses SF;
type Entry=record Value:integer;end;
function Bump(x:Entry):Entry;
begin Inc(x.Value);Result:=x;end;
function Keep(x:Entry):boolean;
begin Inc(x.Value,100);Result:=True;end;
begin
  var first:Entry;first.Value:=7;var entries:=Arr(first);var mapped:=entries.Tr(Bump);var filtered:=entries.Filt(Keep);
  Writeln(entries[0].Value,'|',mapped[0].Value,'|',filtered[0].Value,'|',first.Value);
  Tr(entries,Bump);Writeln(entries[0].Value,'|',mapped[0].Value,'|',filtered[0].Value);
  var empty:=new integer[0];Writeln(empty.Tr(x->x).Length,'|',empty.Filt(x->True).Length,'|',empty.Rev.Cnt);
end.