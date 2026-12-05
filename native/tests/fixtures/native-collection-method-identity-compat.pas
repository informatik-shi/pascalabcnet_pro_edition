program NativeCollectionMethodIdentity;
uses System.Collections.Generic,Collections;
type Adder=integer->();Getter=()->integer;TextFunction=()->string;Printer=()->();
begin
 var stack:=new Collections.Stack<integer>;stack.Push(1);
 var a:Adder:=stack.Push;var b:Adder:=stack.Push;var addEq:=EqualityComparer&<Adder>.Default;
 Writeln(a=b,'|',addEq.Equals(a,b),'|',addEq.GetHashCode(a)=addEq.GetHashCode(b),'|',stack.Top);
 var popFirst:Getter:=stack.Pop;var popSecond:Getter:=stack.Pop;var peek:Getter:=stack.Top;var getEq:=EqualityComparer&<Getter>.Default;
 Writeln(getEq.Equals(popFirst,popSecond),'|',getEq.Equals(popFirst,peek),'|',getEq.GetHashCode(popFirst)=getEq.GetHashCode(popSecond),'|',stack.Top);
 var textOne:TextFunction:=stack.ToString;var textTwo:TextFunction:=stack.ToString;var textEq:=EqualityComparer&<TextFunction>.Default;
 Writeln(textEq.Equals(textOne,textTwo),'|',textEq.GetHashCode(textOne)=textEq.GetHashCode(textTwo));
 var data:=new DynArray<integer>;var dataAdd:Adder:=data.Add;var dataAgain:Adder:=data.Add;var removeValue:Adder:=data.Remove;
 Writeln(addEq.Equals(dataAdd,dataAgain),'|',addEq.Equals(dataAdd,removeValue),'|',data.Count);
 var map:=new AssocArray<integer,integer>;var printFirst:Printer:=map.Print;var printAgain:Printer:=map.Print;var printLine:Printer:=map.Println;var printEq:=EqualityComparer&<Printer>.Default;
 Writeln(printEq.Equals(printFirst,printAgain),'|',printEq.Equals(printFirst,printLine));
 var nodes:=new Collections.LinkedList<integer>;var appendFirst:Adder:=nodes.AddLast;var appendAgain:Adder:=nodes.AddLast;Writeln(addEq.Equals(appendFirst,appendAgain));
 Writeln((new HashSet<Adder>(Arr(a,b,dataAdd,dataAgain,removeValue))).Count);
end.
