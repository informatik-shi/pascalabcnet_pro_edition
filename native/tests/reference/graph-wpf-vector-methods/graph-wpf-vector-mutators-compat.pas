uses GraphWPF;
type Holder=class
  storage:Vector:=Vect(3,4);
  gets,sets:integer;
  function ReadValue:Vector;
  begin Inc(gets);Result:=storage;end;
  procedure WriteValue(v:Vector);
  begin Inc(sets);storage:=v;end;
  property Value:Vector read ReadValue write WriteValue;
end;
var indexes:integer;
function Index:integer;
begin Inc(indexes);Write('I');Result:=1;end;
begin
  var h:=new Holder;h.Value.Normalize;
  Writeln(h.gets,'|',h.sets,'|',h.storage.X,'|',h.storage.Y);
  h.storage.Normalize;Writeln(h.storage.X,'|',h.storage.Y);
  var values:=Arr(Vect(1,2),Vect(3,4));
  values[Index()].Normalize;Writeln(values[1].X,'|',values[1].Y,'|',indexes);
  values[Index()].Negate;Writeln(values[1].X,'|',values[1].Y,'|',indexes);
Window.Close;
end.
