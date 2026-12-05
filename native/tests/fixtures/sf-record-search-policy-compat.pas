uses System.Collections.Generic;
type Item=record(System.IEquatable<Item>)
public value,calls:integer;
constructor(number:integer);begin value:=number;end;
function Equals(other:Item):boolean;begin Inc(calls);Result:=value=other.value;end;
end;
ItemsView=IList<Item>;Bag=ICollection<Item>;
begin
  var data:=Arr(new Item(1),new Item(2),new Item(1));var needle:=new Item(2);
  Writeln(data.Contains(needle,EqualityComparer&<Item>.Default),'|',data[0].calls,'|',data[1].calls,'|',data[2].calls);
  var bagView:Bag:=data;Writeln(bagView.Contains(needle),'|',data[0].calls,'|',data[1].calls,'|',data[2].calls);
  var items:ItemsView:=data;Writeln(items.IndexOf(new Item(1)),'|',data[0].calls,'|',data[1].calls,'|',data[2].calls);
  Writeln(data.IndexOf(new Item(1),1),'|',data[0].calls,'|',data[1].calls,'|',data[2].calls);
  Writeln(data.LastIndexOf(new Item(2),1),'|',data[0].calls,'|',data[1].calls,'|',data[2].calls);
  var list:=data.ToList;Writeln(list.Remove(needle),'|',list[0].calls,'|',list[1].calls,'|',list.Count);
end.