program ListIndexRecordsReference;
uses System;
type Item=record(IComparable<Item>)
  Value:integer;
  Calls:integer;
  function CompareTo(other:Item):integer;
  begin Inc(Calls);Inc(Value,10);Result:=Value.CompareTo(other.Value);end;
end;
begin
  var a:Item;var b:Item;var c:Item;a.Value:=2;b.Value:=1;c.Value:=3;
  var values:=new List<Item>;values.Add(a);values.Add(b);values.Add(c);
  Writeln(values.IndexMin,'|',values[0].Value,'|',values[1].Value,'|',values[2].Value,'|',values[1].Calls);
  Writeln(values.IndexMax,'|',values[0].Value,'|',values[1].Value,'|',values[2].Value,'|',values[2].Calls);
  Writeln(values.LastIndexMin,'|',values.LastIndexMax,'|',values.IndexMin(1),'|',values.LastIndexMax(1));
end.