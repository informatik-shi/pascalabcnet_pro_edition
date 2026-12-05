program SFArrayReceiverStateReference;
uses SF;
var comparisons:integer;receivers:integer;
type Item=class
public
  function Equals(other:Object):boolean;override;
  begin Inc(comparisons);Result:=other<>nil;end;
end;
function Values:array of integer;begin Inc(receivers);Result:=Arr(1,2);end;
begin
  var instanceValue:=new Item;var items:=Arr(instanceValue,instanceValue);
  Writeln(items.Eq(items),'|',comparisons);
  Writeln(Values.H,'|',Values.Cnt,'|',Values.Eq(Arr(1,2)),'|',receivers);
end.