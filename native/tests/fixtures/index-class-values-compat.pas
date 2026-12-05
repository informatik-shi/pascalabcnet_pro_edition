program IndexClassValuesReference;
uses SF,System;
var comparisons:integer;
type Item=class(IComparable<Item>)
public
  Value:integer;
  function CompareTo(other:Item):integer;
  begin Inc(comparisons);Result:=if other=nil then 1 else Value.CompareTo(other.Value);end;
end;
begin
  var itemValue:=new Item;var values:=new Item[2];values[0]:=itemValue;
  Writeln(comparisons);
  values[0]:=nil;values[1]:=itemValue;Writeln(values.IMin,'|',values.IMax,'|',comparisons);
  values[0]:=itemValue;Writeln(values.IMin,'|',comparisons);
end.