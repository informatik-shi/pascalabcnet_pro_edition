program SFIndexRecordsReference;
uses SF,System;
type Item=record(IComparable<Item>)
  Value:integer;
  Calls:integer;
  function CompareTo(other:Item):integer;
  begin Inc(Calls);Inc(Value,10);Result:=Value.CompareTo(other.Value);end;
end;
begin
  var a:Item;var b:Item;var c:Item;a.Value:=2;b.Value:=1;c.Value:=3;
  var values:=Arr(a,b,c);Writeln(values.IMin,'|',values[0].Value,'|',values[1].Value,'|',values[2].Value,'|',values[1].Calls);
  values:=Arr(a,b,c);Writeln(values.IMax,'|',values[0].Value,'|',values[1].Value,'|',values[2].Value,'|',values[2].Calls);
end.