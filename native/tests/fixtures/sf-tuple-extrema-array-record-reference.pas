program SFTupleExtremaRecordsReference;
uses SF,System;
type Item=record(IComparable<Item>)
  key,n:integer;
  function CompareTo(other:Item):integer;
  begin Inc(n);Write(key,':',n,'/');Result:=key.CompareTo(other.key);end;
end;
begin
  var a,b,c:Item;a.key:=3;b.key:=1;c.key:=2;var values:=(a,b,c);
  var minimum:=values.Min;Writeln('|',minimum.key,'|',minimum.n,'|',values.Item2.n);
  var maximum:=values.Max;Writeln('|',maximum.key,'|',maximum.n,'|',values.Item3.n);
  var source:=Arr(a,b,c);var low:=Min&<Item>(source);Writeln('|',low.key,'|',low.n,'|',source[1].n);
  low:=source.Min;Writeln('|',low.key,'|',low.n,'|',source[1].n);
end.