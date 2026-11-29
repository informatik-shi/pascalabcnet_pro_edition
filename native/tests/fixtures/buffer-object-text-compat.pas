program BufferObjectText;
uses Collections;
type Counter=record
 public n:integer;
 function ToString:string;override;
 begin Inc(n);Result:='R'+n.ToString;end;
end;
Item=class
 public calls:integer;
 function ToString:string;override;
 begin Inc(calls);Result:='C'+calls.ToString;end;
end;
begin
 var r:Counter;r.n:=5;var boxed:Object:=r;
 var data:=new Collections.DynArray<Object>;data.Add(boxed);data.Add(12);
 Writeln(data.ToString,'|',Counter(boxed).n);Writeln(data.ToString,'|',Counter(boxed).n);
 var setData:=new Collections.SimpleSet<Object>;setData.Add(boxed);
 Writeln(setData.ToString,'|',Counter(boxed).n);
 var map:=new Collections.AssocArray<Object,Object>;map[boxed]:=boxed;
 Write(map.ToString);Writeln('|',Counter(boxed).n);
 var nodes:=new Collections.LinkedList<Object>;nodes.AddLast(boxed);nodes.AddLast(boxed);
 Writeln(nodes.ToString,'|',Counter(boxed).n);
 var value:=new Item;
 var classes:=new Collections.DynArray<Item>;classes.Add(value);Writeln(classes.ToString,'|',value.calls);
 var classSet:=new Collections.SimpleSet<Item>;classSet.Add(value);Writeln(classSet.ToString,'|',value.calls);
 var classMap:=new Collections.AssocArray<Item,Item>;classMap[value]:=value;Write(classMap.ToString);Writeln('|',value.calls);
 var classNodes:=new Collections.LinkedList<Item>;classNodes.AddLast(value);classNodes.AddLast(value);Writeln(classNodes.ToString,'|',value.calls);
end.
