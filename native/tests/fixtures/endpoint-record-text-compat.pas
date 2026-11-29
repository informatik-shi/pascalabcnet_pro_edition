program EndpointRecordText;
uses Collections;
type Counter=record
 public n:integer;
 function ToString:string;override;
 begin Inc(n);Result:='R'+n.ToString;end;
end;
Plain=record public n:integer;end;
begin
 var r:Counter;r.n:=10;
 var s:=new Collections.Stack<Counter>;s.Push(r);
 Writeln(s.ToString,'|',s.Top.n,'|',r.n);
 Writeln(s.ToString,'|',s.Top.n);
 var saved:()->string:=s.ToString;Writeln(saved(),'|',s.Top.n);
 var q:=new Collections.Queue<Counter>;q.Enqueue(r);
 Writeln(q.ToString,'|',q.Top.n,'|',r.n);
 Writeln(q.ToString,'|',q.Top.n);
 var queueSaved:()->string:=q.ToString;Writeln(queueSaved(),'|',q.Top.n);
 var plainValue:Plain;plainValue.n:=4;
 var ps:=new Collections.Stack<Plain>;ps.Push(plainValue);Writeln(ps.ToString);
 var pq:=new Collections.Queue<Plain>;pq.Enqueue(plainValue);Writeln(pq.ToString);
end.
