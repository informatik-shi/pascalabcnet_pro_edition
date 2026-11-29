program InterfaceCollectionText;
uses Collections;
type IValue=interface function ReadValue:integer;end;
Counter=record(IValue)
 public n:integer;
 function ReadValue:integer:=n;
 function ToString:string;override;
 begin Inc(n);Result:='R'+n.ToString;end;
end;
begin
 var original:Counter;original.n:=10;var value:IValue:=original;
 var stack:=new Collections.Stack<IValue>;stack.Push(value);
 Writeln(stack.ToString,'|',value.ReadValue,'|',original.n);
 var queue:=new Collections.Queue<IValue>;queue.Enqueue(value);
 Writeln(queue.ToString,'|',value.ReadValue);
 var data:=new Collections.DynArray<IValue>;data.Add(value);
 Writeln(data.ToString,'|',value.ReadValue);
 var setData:=new Collections.SimpleSet<IValue>;setData.Add(value);
 Writeln(setData.ToString,'|',value.ReadValue);
 var map:=new Collections.AssocArray<IValue,IValue>;map[value]:=value;
 Write(map.ToString);Writeln('|',value.ReadValue);
 var nodes:=new Collections.LinkedList<IValue>;nodes.AddLast(value);nodes.AddLast(value);
 Writeln(nodes.ToString,'|',value.ReadValue);
 var saved:()->string:=data.ToString;Writeln(saved(),'|',value.ReadValue);
 var nilQueue:=new Collections.Queue<IValue>;nilQueue.Enqueue(nil);Writeln('[',nilQueue.ToString,']');
end.
