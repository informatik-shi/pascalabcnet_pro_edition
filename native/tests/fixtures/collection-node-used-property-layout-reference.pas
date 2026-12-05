program CollectionObjectState;
uses System,System.Collections.Generic,Collections;
type IntStack=Collections.Stack<integer>;IntQueue=Collections.Queue<integer>;NodeValue=SingleNode<integer>;
Holder=record data:IntStack;end;
begin
 var stack:=new IntStack;stack.Push(1);var boxed:Object:=stack;var other:Object:=new IntStack;
 Writeln('identity|',boxed=Object(stack),'|',boxed.Equals(stack),'|',boxed.Equals(other),'|',stack.Equals(stack));
 var first:()->string:=stack.ToString;var second:()->string:=boxed.ToString;var comparer:=EqualityComparer&<()->string>.Default;
 Writeln('methods|',comparer.Equals(first,second),'|',comparer.GetHashCode(first)=comparer.GetHashCode(second));
 var savedEquals:Object->boolean:=stack.Equals;var savedHash:()->integer:=stack.GetHashCode;
 Writeln('saved|',savedEquals(boxed),'|',savedEquals(other),'|',savedHash()=boxed.GetHashCode);
 var item:Holder;item.data:=stack;var copy:=item;Writeln('record|',Object(item).Equals(copy));
 var keys:=new HashSet<Object>;Writeln('keys|',keys.Add(stack),'|',keys.Add(boxed),'|',keys.Add(other),'|',keys.Count);
 var node:=new NodeValue(3,nil);node.Next:=node;Writeln('cycle|',node);Writeln('cycle-object|',Object(node));
 var nodeBox:Object:=node;var back:=NodeValue(nodeBox);back.Data:=4;Writeln('node|',node.Data,'|',node.ToString);
 var nilStack:IntStack;var nilObject:Object:=nilStack;var nilBack:=IntStack(nilObject);Writeln('nil|',nilObject=nil,'|',nilBack=nil);
end.
