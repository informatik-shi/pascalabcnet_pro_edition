program SFArrayEqualityContractReference;
uses SF,System,System.Collections.Generic;
var typedCalls:integer;objectCalls:integer;
type Item=class(IEquatable<Item>)
public
  function Equals(other:Item):boolean;
  begin Inc(typedCalls);Result:=False;end;
  function Equals(other:Object):boolean;override;
  begin Inc(objectCalls);Result:=True;end;
end;
begin
  var a:=new Item;var b:=new Item;var first:=Arr(a);var second:=Arr(b);
  Writeln(first.Eq(first),'|',typedCalls,'|',objectCalls);
  Writeln(first.Eq(second),'|',typedCalls,'|',objectCalls);
  Writeln(EqualityComparer&<Item>.Default.Equals(a,b),'|',typedCalls,'|',objectCalls);
end.