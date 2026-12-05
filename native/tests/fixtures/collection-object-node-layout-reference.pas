program CollectionObjectReferences;
uses System,Collections;
type IntStack=Collections.Stack<integer>;
procedure Show(labelText:string;value,aliasValue:Object);
begin Writeln(labelText,'|',value.ToString,'|',value.Equals(aliasValue),'|',value.GetHashCode=aliasValue.GetHashCode);end;
begin
 var stack:=new Collections.Stack<integer>;stack.Push(1);Show('stack',stack,stack);
 var queue:=new Collections.Queue<integer>;queue.Enqueue(2);Show('queue',queue,queue);
 var data:=new DynArray<integer>;data.Add(3);Show('data',data,data);
 var setData:=new SimpleSet<integer>;setData.Add(4);Show('set',setData,setData);
 var map:=new AssocArray<integer,integer>;map[1]:=5;Show('map',map,map);
 var linked:=new Collections.LinkedList<integer>;linked.AddLast(6);Show('linked',linked,linked);
 var singleNode:=new SingleNode<integer>(7,nil);Show('single',singleNode,singleNode);
 var linkedNode:=new LinkedListNode<integer>(8,nil,nil);Show('node',linkedNode,linkedNode);
 var boxed:Object:=stack;var back:=IntStack(boxed);back.Push(9);Writeln('cast|',stack.ToString,'|',boxed.GetType=typeof(Collections.Stack<integer>));
 var saved:()->string:=boxed.ToString;stack.Push(10);Writeln('saved|',saved());
 Writeln('direct|',stack);Writeln('object|',boxed);Writeln('single-direct|',singleNode);Writeln('single-object|',Object(singleNode));
end.
