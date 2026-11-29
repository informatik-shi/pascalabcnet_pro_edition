program BufferRecordText;
uses Collections;
type Counter=record
 public n:integer;
 function ToString:string;override;
 begin Inc(n);Result:='R'+n.ToString;end;
end;
begin
 var r:Counter;r.n:=10;
 var data:=new Collections.DynArray<Counter>;data.Add(r);
 Writeln(data.ToString,'|',data[0].n,'|',r.n);
 Writeln(data.ToString,'|',data[0].n);
 var setData:=new Collections.SimpleSet<Counter>;setData.Add(r);
 Writeln(setData.ToString);Writeln(setData.ToString);
 var map:=new Collections.AssocArray<integer,Counter>;map[1]:=r;
 Write(map.ToString);Writeln('|',map[1].n);Write(map.ToString);Writeln('|',map[1].n);
 var nodes:=new Collections.LinkedList<Counter>;nodes.AddLast(r);
 Writeln(nodes.ToString,'|',nodes.First.Value.n);Writeln(nodes.ToString,'|',nodes.First.Value.n);
end.
