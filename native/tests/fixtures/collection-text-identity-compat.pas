program CollectionTextIdentity;
uses System.Collections.Generic,Collections;
type TextFunction=()->string;
procedure Show(a,b:TextFunction);
begin var comparer:=EqualityComparer&<TextFunction>.Default;Writeln(comparer.Equals(a,b),'|',comparer.GetHashCode(a)=comparer.GetHashCode(b));end;
begin
 var stack:=new Collections.Stack<integer>;Show(stack.ToString,stack.ToString);
 var queue:=new Collections.Queue<integer>;Show(queue.ToString,queue.ToString);
 var data:=new DynArray<integer>;Show(data.ToString,data.ToString);
 var setData:=new SimpleSet<integer>;Show(setData.ToString,setData.ToString);
 var map:=new AssocArray<integer,integer>;Show(map.ToString,map.ToString);
 var nodes:=new Collections.LinkedList<integer>;Show(nodes.ToString,nodes.ToString);
 var first:TextFunction:=stack.ToString;var other:=new Collections.Stack<integer>;var different:TextFunction:=other.ToString;
 Writeln(EqualityComparer&<TextFunction>.Default.Equals(first,different));
end.
