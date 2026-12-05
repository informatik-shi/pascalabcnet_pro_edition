uses System.Collections.Generic;
type Item=record(System.IEquatable<Item>)
public value,calls:integer;
constructor(number:integer);begin value:=number;end;
function Equals(other:Item):boolean;begin Inc(calls);Result:=value=other.value;end;
end;
begin
  var data:=Arr(new Item(1),new Item(2),new Item(1));var needle:=new Item(2);
  Writeln(data.IndexOf(needle),'|',data[0].calls,'|',data[1].calls,'|',data[2].calls,'|',needle.calls);
  Writeln(data.LastIndexOf(new Item(1)),'|',data[0].calls,'|',data[1].calls,'|',data[2].calls);
  Writeln(data.Contains(needle),'|',data[0].calls,'|',data[1].calls,'|',data[2].calls);
  var items:=data.ToList;
  Writeln(items.Contains(needle),'|',items[0].calls,'|',items[1].calls,'|',items[2].calls);
  Writeln(items.IndexOf(needle),'|',items[0].calls,'|',items[1].calls,'|',items[2].calls);
  Writeln(items.LastIndexOf(new Item(1)),'|',items[0].calls,'|',items[1].calls,'|',items[2].calls);
end.