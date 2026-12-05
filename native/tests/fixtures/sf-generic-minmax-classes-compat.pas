program GenericMinMaxClassesReference;
uses System;
type Item=class(IComparable<Item>)
  public key,id,calls:integer;
  function CompareTo(other:Item):integer;
  begin Inc(calls);Write(id,'/');Result:=key.CompareTo(other.key);end;
end;
Plain=class end;
begin
  var shared:=new Item;shared.key:=7;shared.id:=1;var best:=Min&<Item>(shared,shared);Writeln('|',best=shared,'|',shared.calls);
  var missing:Item;best:=Min&<Item>(missing,nil);Writeln(best=nil);
  var small:=new Item;small.key:=3;small.id:=2;best:=Min&<Item>(Arr(missing,shared,small,missing));Writeln('|',best.id);
  var entry:=new Plain;var same:=Min&<Plain>(entry,nil);Writeln(same=entry);
end.