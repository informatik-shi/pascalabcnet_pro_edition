uses SF,System;
type Item=record(IComparable<Item>)
  key,id,n:integer;
  function CompareTo(other:Item):integer;
  begin Inc(n);Write(id,'>',other.id,'/');Result:=key.CompareTo(other.key);end;
end;
begin
  var a,b,c,d:Item;a.key:=2;a.id:=1;b.key:=1;b.id:=2;c.key:=2;c.id:=3;d.key:=1;d.id:=4;var values:=Arr(a,b,c,d);
  var ordered:=values.Ord;Write('Q|');var sorted:=ordered.ToArray;Writeln;foreach var entry in sorted do Write(entry.id,':',entry.n,'/');Writeln('|',values[0].n,'|',values[1].n);
  var descending:=values.OrdD.ToArray;Writeln;foreach var entry in descending do Write(entry.id,':',entry.n,'/');Writeln;
  var singleton:=Arr(a);var one:=singleton.Ord.ToArray;Writeln('|',one[0].n,'|',singleton[0].n);
end.