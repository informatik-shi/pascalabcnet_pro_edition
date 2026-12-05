program GenericMinMaxRecordsReference;
uses System;
type Item=record(IComparable<Item>)
  key,n:integer;
  function CompareTo(other:Item):integer;
  begin Inc(n);Write(key,':',n,'/');Result:=key.CompareTo(other.key);end;
end;
Plain=record value:integer;end;
begin
  var a,b,c:Item;a.key:=3;b.key:=1;c.key:=2;var values:=Arr(a,b,c);
  var low:=Min&<Item>(values);Writeln('|',low.key,'|',low.n,'|',values[1].n);
  var high:=Max&<Item>(a,b,c);Writeln('|',high.key,'|',high.n,'|',b.n);
  var plainValue:Plain;plainValue.value:=7;var saved:=Min&<Plain>(plainValue);Writeln(saved.value);
end.