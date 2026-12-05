program SFObjectStringReference;
uses SF,Collections;
type BoxValue=record
  Count:integer;
  function ToString:string;override;
  begin Inc(Count);Result:=Count.ToString;end;
end;
Custom=class
public
  function ToString:string;override:='custom';
end;
Own=class
public
  function ToS:string:='own';
end;
begin
  var number:=42;var text:='hello';var values:=Arr(1,2);
  Writeln(number.ToS,'|',text.ToS,'|',values.ToS);
  var recordValue:BoxValue;recordValue.Count:=7;
  Writeln(recordValue.ToS,'|',recordValue.Count);
  var boxed:Object:=recordValue;
  Writeln(boxed.ToS,'|',boxed.ToS,'|',recordValue.Count);
  var customValue:=new Custom;var ownValue:=new Own;
  Writeln(customValue.ToS,'|',ownValue.ToS);
  var stackValue:=new Stack<integer>;stackValue.Push(5);Writeln(stackValue.ToS);
end.