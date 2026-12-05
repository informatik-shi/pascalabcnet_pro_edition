uses SF,System;
type Item=class(IComparable<Item>)
public key,n:integer;
constructor(value:integer);begin key:=value;end;
function CompareTo(other:Item):integer;
begin Inc(n);Write(key,':',other.key,'/');Result:=key.CompareTo(other.key);end;
end;
var calls:integer;
function Source:(integer,integer,integer);begin Inc(calls);Write('S');Result:=(3,1,2);end;
begin
  var minimum:=Source.Min;Writeln('|',minimum,'|',calls);
  var maximum:=Source.Max;Writeln('|',maximum,'|',calls);
  var first:=new Item(3);var second:=new Item(1);var last:=new Item(2);var values:=(first,second,last);
  var low:=values.Min;Writeln('|',low=second,'|',first.n,'|',second.n,'|',last.n);
  var high:=values.Max;Writeln('|',high=first,'|',first.n,'|',second.n,'|',last.n);
  var absent:Item;var references:=(absent,second,absent);Writeln(references.Min=second,'|',references.Max=second);
  var empty:=(absent,absent);Writeln(empty.Min=nil,'|',empty.Max=nil);
  var tie:=new Item(1);var ties:=(second,tie);Writeln(ties.Min=second,'|',ties.Max=second);
  var named:System.Tuple<integer,integer>:=new System.Tuple<integer,integer>(7,2);Writeln(named.Min,'|',named.Max);
  Writeln(values.Min&<Item>()=second);
end.