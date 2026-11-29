program EndpointMethodValuesCompatibility;
uses Collections;
begin
 var stackValue:=new Stack<integer>;
 var pushValue:integer->():=stackValue.Push;
 var popValue:()->integer:=stackValue.Pop;
 var topValue:()->integer:=stackValue.Top;
 var emptyStack:()->boolean:=stackValue.IsEmpty;
 var stackText:()->string:=stackValue.ToString;
 pushValue(7);pushValue(8);
 Writeln(topValue(),'|',popValue(),'|',stackText(),'|',emptyStack());
 Writeln(popValue(),'|',emptyStack());
 var queueValue:=new Queue<integer>;
 var enqueueValue:=queueValue.Enqueue;
 var dequeueValue:()->integer:=queueValue.Dequeue;
 var queueTop:()->integer:=queueValue.Top;
 var emptyQueue:()->boolean:=queueValue.IsEmpty;
 var queueText:()->string:=queueValue.ToString;
 enqueueValue(7);enqueueValue(8);
 Writeln(queueTop(),'|',dequeueValue(),'|',queueText(),'|',emptyQueue());
 Writeln(dequeueValue(),'|',emptyQueue());
 var printValue:()->():=queueValue.Print;
 var printlnValue:()->():=queueValue.Println;
 enqueueValue(9);printValue();Write('|');printlnValue();
end.
