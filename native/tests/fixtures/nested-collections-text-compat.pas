program NestedCollectionsText;
uses System,Collections;
type Numbers=Collections.Stack<integer>;
begin
 var innerValues:=new Numbers;innerValues.Push(1);innerValues.Push(2);
 var stack:=new Collections.Stack<Numbers>;stack.Push(innerValues);Writeln('stack|',stack.ToString);
 var queue:=new Collections.Queue<Numbers>;queue.Enqueue(innerValues);Writeln('queue|',queue.ToString);
 var data:=new DynArray<Numbers>;data.Add(innerValues);Writeln('data|',data.ToString);
 var setData:=new SimpleSet<Numbers>;setData.Add(innerValues);Writeln('set|',setData.ToString);
 var map:=new AssocArray<Numbers,Numbers>;map[innerValues]:=innerValues;Write('map|',map.ToString);
 var nodes:=new Collections.LinkedList<Numbers>;nodes.AddLast(innerValues);Writeln('linked|',nodes.ToString);
 var tupleData:=new Collections.Stack<Tuple<Numbers,integer>>;tupleData.Push(Tuple.Create(innerValues,3));Writeln('tuple|',tupleData.ToString);
 var saved:()->string:=data.ToString;innerValues.Push(4);Writeln('saved|',saved());
 var nilQueue:=new Collections.Queue<Numbers>;nilQueue.Enqueue(nil);Writeln('nil|[',nilQueue.ToString,']');
end.
