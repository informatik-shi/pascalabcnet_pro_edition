program LinkedMethodValuesCompatibility;
uses Collections;
type Node=LinkedListNode<integer>;
begin
 var values:=new LinkedList<integer>;
 var addFirstValue:=values.AddFirst;
 var addLastValue:integer->():=values.AddLast;
 var addBeforeValue:(Node,integer)->():=values.AddBefore;
 var addAfterValue:(Node,integer)->():=values.AddAfter;
 var removeValue:Node->():=values.Remove;
 var removeFirstValue:()->():=values.RemoveFirst;
 var removeLastValue:()->():=values.RemoveLast;
 var textValue:()->string:=values.ToString;
 addFirstValue(7);addLastValue(9);
 var firstNode:=values.First;
 addBeforeValue(firstNode,6);addAfterValue(firstNode,8);
 Writeln(textValue());
 removeValue(firstNode);Writeln(textValue(),'|',firstNode.Value);
 removeFirstValue();removeLastValue();Writeln(textValue());
 var printValue:()->():=values.Print;
 var printlnValue:()->():=values.Println;
 printValue();Write('|');printlnValue();
end.
