uses Collections;
type
 NodeAlias=Collections.SingleNode<integer>;StackAlias=Collections.Stack<integer>;QueueAlias=Collections.Queue<integer>;
 ArrayAlias=Collections.DynArray<integer>;SetAlias=Collections.SimpleSet<integer>;MapAlias=Collections.AssocArray<string,integer>;
 ListAlias=Collections.LinkedList<integer>;LinkAlias=Collections.LinkedListNode<integer>;
begin
 Writeln(typeof(NodeAlias)=typeof(SingleNode<integer>),'|',typeof(StackAlias)=typeof(Stack<integer>),'|',typeof(QueueAlias)=typeof(Queue<integer>));
 Writeln(typeof(ArrayAlias)=typeof(DynArray<integer>),'|',typeof(SetAlias)=typeof(SimpleSet<integer>),'|',typeof(MapAlias)=typeof(AssocArray<string,integer>));
 Writeln(typeof(ListAlias)=typeof(LinkedList<integer>),'|',typeof(LinkAlias)=typeof(LinkedListNode<integer>));
 var node:=new Collections.SingleNode<integer>(7,nil);var stack:=new Collections.Stack<integer>;var queue:=new Collections.Queue<integer>;
 var arrayValue:=new Collections.DynArray<integer>;var setValue:=new Collections.SimpleSet<integer>;var mapValue:=new Collections.AssocArray<string,integer>;
 var listValue:=new Collections.LinkedList<integer>;var linkValue:=new Collections.LinkedListNode<integer>(8,nil,nil);
 Writeln(node.GetType=typeof(NodeAlias),'|',stack.GetType=typeof(StackAlias),'|',queue.GetType=typeof(QueueAlias));
 Writeln(arrayValue.GetType=typeof(ArrayAlias),'|',setValue.GetType=typeof(SetAlias),'|',mapValue.GetType=typeof(MapAlias));
 Writeln(listValue.GetType=typeof(ListAlias),'|',linkValue.GetType=typeof(LinkAlias));
 stack.Push(3);queue.Enqueue(4);Writeln(stack.Pop,'|',queue.Dequeue,'|',node.Data,'|',linkValue.Value);
end.