program BufferTextMutation;
uses Collections;
type Counter=record
 public n:integer;
 function ToString:string;override;
end;
var data:Collections.DynArray<Counter>;mode:integer;
function Counter.ToString:string;
begin
 Inc(n);var action:=mode;mode:=0;
 case action of
 1:begin data.Reserve(100);n+=10;end;
 2:begin var extra:Counter;extra.n:=90;data.Add(extra);end;
 3:data.Resize(0);
 4:data.Remove(0);
 5:begin Write('[',data.ToString,']');end;
 end;
 Result:='R'+n.ToString;
end;
begin
 for var action:=1 to 5 do begin
  data:=new Collections.DynArray<Counter>;
  var first,second:Counter;first.n:=10;second.n:=20;
  data.Add(first);data.Add(second);mode:=action;
  Writeln(data.ToString,'|',data.Count);
  if data.Count>0 then Writeln(data[0].n);
 end;
end.
