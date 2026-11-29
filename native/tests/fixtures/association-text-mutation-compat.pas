program AssociationTextMutation;
uses Collections;
type Item=class
 public id:integer;
 constructor Create(value:integer);begin id:=value;end;
 function ToString:string;override;
end;
var map:Collections.AssocArray<integer,Item>;
 nodes:Collections.LinkedList<Item>;mode:integer;
function Item.ToString:string;
begin
 var action:=mode;mode:=0;
 if action=1 then map[2]:=new Item(2);
 if action=2 then nodes.AddLast(new Item(3));
 Result:='C'+id.ToString;
end;
begin
 map:=new Collections.AssocArray<integer,Item>;
 map[1]:=new Item(1);mode:=1;Write(map.ToString);Writeln('|',map[2].id);
 Write(map.ToString);Writeln('|');
 nodes:=new Collections.LinkedList<Item>;nodes.AddLast(new Item(1));nodes.AddLast(new Item(2));
 mode:=2;Writeln(nodes.ToString,'|',nodes.Last.Value.id);
end.
