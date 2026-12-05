uses System;
type CallbackAction=procedure;
var callback:CallbackAction;
type Item=class(IComparable<Item>)
public key:integer;
constructor(value:integer);begin key:=value;end;
function CompareTo(other:Item):integer;
begin if callback<>nil then callback();Result:=key.CompareTo(other.key);end;
end;
begin
  var first:=new Item(3);var second:=new Item(1);var last:=new Item(2);var replacement:=new Item(9);var values:=Arr(first,second,last);var calls:=0;
  callback:=()->begin Inc(calls);values[1]:=replacement;end;
  var minimum:=values.Min;Writeln(minimum.key,'|',values[1].key,'|',calls);
  values[1]:=second;calls:=0;minimum:=Min&<Item>(values);Writeln(minimum.key,'|',values[1].key,'|',calls);
end.