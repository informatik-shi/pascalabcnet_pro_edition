program EndpointObjectText;
uses Collections;
type Counter=record
 public n:integer;
 function ToString:string;override;
 begin Inc(n);Result:='R'+n.ToString;end;
end;
begin
 var r:Counter;r.n:=5;var boxed:Object:=r;
 var s:=new Collections.Stack<Object>;s.Push(boxed);s.Push(12);
 Writeln(s.ToString,'|',Counter(boxed).n);
 Writeln(s.ToString,'|',Counter(boxed).n);
 var q:=new Collections.Queue<Object>;q.Enqueue(boxed);q.Enqueue('abc');
 Writeln(q.ToString,'|',Counter(boxed).n);
 Writeln(q.ToString,'|',Counter(boxed).n);
 var missing:Object;var nilQueue:=new Collections.Queue<Object>;nilQueue.Enqueue(missing);Writeln('[',nilQueue.ToString,']');
end.
