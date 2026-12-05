program SFDictionaryStateReference;
uses SF,System;
type Entry=record Value:integer;end;
KeyValue=class(IEquatable<KeyValue>)
public
  ID:integer;
  function Equals(other:KeyValue):boolean:=ID=other.ID;
  function Equals(other:Object):boolean;override:=False;
  function GetHashCode:integer;override:=1;
end;
Holder=class
public
  function ToD(n:integer):integer:=n+10;
end;
function Key(x:Entry):integer;
begin Inc(x.Value);Result:=x.Value;end;
function Value(x:Entry):integer;
begin Inc(x.Value,10);Result:=x.Value;end;
begin
  var entryValue:Entry;entryValue.Value:=7;var entries:=Arr(entryValue);var d:=entries.ToD(Key,Value);Writeln(d[8],'|',entries[0].Value,'|',entryValue.Value);
  var preserved:=entries.ToD(Key);Writeln(preserved[8].Value);
  var a:=new KeyValue;a.ID:=1;var b:=new KeyValue;b.ID:=2;var c:=new KeyValue;c.ID:=2;
  var keys:=Arr(a,b).ToD(x->x);Writeln(keys.Count,'|',keys.ContainsKey(c),'|',keys[c]=b);
  var text:='abc';var chars:=text.ToD(x->x);Writeln(chars['b']);
  var instance:=new Holder;Writeln(instance.ToD(3));
end.