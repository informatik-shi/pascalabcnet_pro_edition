uses System;
type Item=class(IComparable<Item>)
public key,n:integer;
constructor(value:integer);begin key:=value;end;
function CompareTo(other:Item):integer;
begin Inc(n);if other=nil then Result:=1 else Result:=key.CompareTo(other.key);end;
end;
begin
  var first:=new Item(3);var second:=new Item(1);var last:=new Item(2);var values:=Arr(first,second,last);
  Writeln(values.Min=second,'|',first.n,'|',second.n,'|',last.n);
  Writeln(values.Max=first,'|',first.n,'|',second.n,'|',last.n);
  var absent:Item;var references:=Arr(absent,second);Writeln(references.Min=nil,'|',references.Max=second);
  var tie:=new Item(1);var ties:=Arr(second,tie);Writeln(ties.Min=second,'|',ties.Max=second);
  var dates:=Arr(new DateTime(2020,1,3),new DateTime(2020,1,1));Writeln(dates.Min.Day,'|',dates.Max.Day);
end.