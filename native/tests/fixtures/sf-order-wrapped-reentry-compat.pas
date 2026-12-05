uses SF,System;
type CallbackAction=procedure;
var callback:CallbackAction;
type Item=class(IComparable<Item>)
public key:integer;
constructor(value:integer);begin key:=value;end;
function CompareTo(other:Item):integer;
begin if callback<>nil then callback();Result:=key.CompareTo(other.key);end;
end;
begin
  var values:=Arr(new Item(3),new Item(1),new Item(2));var query:=values.Ord;var cursor:=query.Take(2).GetEnumerator;var entered:=False;
  callback:=()->begin if not entered then begin entered:=True;Write('R',cursor.MoveNext,'/');end;end;
  var first:=cursor.MoveNext;Write('|',first,'|',cursor.Current.key,'/');while cursor.MoveNext do Write(cursor.Current.key,'/');Writeln;cursor.Dispose;
end.