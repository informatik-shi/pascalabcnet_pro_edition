uses SF,System.Collections.Generic;
var trace:string;
type Item=class(System.IEquatable<Item>)
public value:integer;
constructor(number:integer);begin value:=number;end;
function Equals(other:Item):boolean;begin trace+='T';Result:=(other<>nil) and (value=other.value);end;
function Equals(other:Object):boolean;override;begin trace+='O';Result:=False;end;
end;
Bag=ICollection<Item>;ItemsView=IList<Item>;
begin
  var data:=Arr(new Item(1),new Item(2));var needle:=new Item(1);
  Writeln(data.Contains(needle),'|',trace);trace:='';
  Writeln(data.IndexOf(new Item(2)),'|',trace);trace:='';
  var bagView:Bag:=data;Writeln(bagView.Contains(needle),'|',trace);trace:='';
  Writeln(data.Contains(data[0]),'|',trace);trace:='';
  var list:=data.ToList;Writeln(list.Contains(needle),'|',trace);trace:='';
  var groupItems:=ItemsView(data.GrBy(value->0).First);Writeln(groupItems.Contains(needle),'|',trace);
end.