program ListIndexExplicitRecordsReference;
uses SF,System;
type Item=record(IComparable<Item>)
  Value:integer;
  Calls:integer;
  function IComparable<Item>.CompareTo(other:Item):integer;
  begin Inc(Calls);Result:=Value.CompareTo(other.Value);other.Value:=999;end;
end;
begin
  var a:Item;var b:Item;var c:Item;a.Value:=3;b.Value:=1;c.Value:=2;
  var values:=new List<Item>;values.Add(a);values.Add(b);values.Add(c);Writeln(values.IndexMin,'|',values[1].Calls,'|',values[2].Calls,'|',values[1].Value);
  Writeln(values.IndexMax(1),'|',values[2].Calls);
end.