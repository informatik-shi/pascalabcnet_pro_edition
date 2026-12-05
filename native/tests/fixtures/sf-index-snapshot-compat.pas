program IndexRecordSnapshotReference;
uses SF,System;
type Item=record(IComparable<Item>)
  Value:integer;
  function CompareTo(other:Item):integer;
end;
var sharedValues:array of Item;
function Item.CompareTo(other:Item):integer;
begin
  if Value=4 then sharedValues[0].Value:=-100;
  Result:=Value.CompareTo(other.Value);
end;
begin
  var a:Item;var b:Item;var c:Item;a.Value:=3;b.Value:=4;c.Value:=2;
  sharedValues:=Arr(a,b,c);Writeln(sharedValues.IMin,'|',sharedValues[0].Value);
end.