program SFArrayEqualityRecordsReference;
uses SF;
var comparisons:integer;
type Item=record
  Count:integer;
  function Equals(other:Object):boolean;override;
  begin Inc(comparisons);Inc(Count);Result:=True;end;
end;
Scalar=record Value:real;end;
begin
  var entry:Item;entry.Count:=7;var entries:=Arr(entry);
  Writeln(entries.Eq(entries),'|',comparisons,'|',entries[0].Count);
  var first:Scalar;var second:Scalar;first.Value:=-0.0;second.Value:=0.0;
  var a:=Arr(first);var b:=Arr(second);Writeln(a.Eq(b));
  first.Value:=Double.NaN;second.Value:=Double.NaN;a:=Arr(first);b:=Arr(second);Writeln(a.Eq(b));
end.