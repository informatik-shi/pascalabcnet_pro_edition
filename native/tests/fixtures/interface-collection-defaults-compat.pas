program InterfaceCollectionDefaults;
uses Collections,System;
type IValue=interface function ReadValue:integer;end;
PlainValue=record(IValue)
 public data:^integer;
 function ReadValue:integer:=0;
end;
PlainClass=class(IValue)
 public function ReadValue:integer:=0;
end;
begin
 var original:PlainValue;var value:IValue:=original;var classValue:IValue:=new PlainClass;
 var stack:=new Collections.Stack<IValue>;stack.Push(value);Writeln(stack.ToString);
 var queue:=new Collections.Queue<IValue>;queue.Enqueue(value);Writeln(queue.ToString);
 var data:=new Collections.DynArray<IValue>;data.Add(value);Writeln(data.ToString);
 var setData:=new Collections.SimpleSet<IValue>;setData.Add(value);Writeln(setData.ToString);
 var map:=new Collections.AssocArray<IValue,IValue>;map[value]:=classValue;Write(map.ToString);
 var nodes:=new Collections.LinkedList<IValue>;nodes.AddLast(value);nodes.AddLast(classValue);Writeln(nodes.ToString);
 var primitive:IComparable:=7;var comparables:=new Collections.Stack<IComparable>;comparables.Push(primitive);Writeln(comparables.ToString);
end.
