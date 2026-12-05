uses SF,System.Linq,System.Collections.Generic;
var trace:string;
type Item=record(System.IEquatable<Item>)
public value,calls:integer;
constructor(number:integer);begin value:=number;end;
function Equals(other:Item):boolean;begin Inc(calls);trace+='E';Result:=value=other.value;end;
end;
ItemsView=IList<Item>;
begin
  var entry:=Arr(new Item(1),new Item(2),new Item(3)).GrBy(value->0).First;var items:=ItemsView(entry);
  Writeln(items.Contains(new Item(1)),'|',items.IndexOf(new Item(3)),'|',trace);
  Writeln(items[0].calls,'|',items[1].calls,'|',items[2].calls);
  var copied:=items[0];copied.value:=9;Writeln(items[0].value,'|',copied.value);
  var target:=new Item[3];items.CopyTo(target,0);target[0].value:=8;Writeln(items[0].value,'|',target[0].value);
end.