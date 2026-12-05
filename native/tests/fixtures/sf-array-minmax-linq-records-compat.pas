uses System;
type Item=record(IComparable)
  key,n:integer;
  function CompareTo(other:Object):integer;
  begin Inc(n);var candidate:=Item(other);Write(key,':',n,'/');Result:=key.CompareTo(candidate.key);end;
end;
begin
  var a,b,c:Item;a.key:=3;b.key:=1;c.key:=2;var values:=Arr(a,b,c);
  var minimum:=values.Min;Writeln('|',minimum.key,'|',minimum.n,'|',values[1].n);
  var maximum:=values.Max;Writeln('|',maximum.key,'|',maximum.n,'|',values[2].n);
end.