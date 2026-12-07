uses GraphABC;
var getters:=0;setters:=0;
type Holder=class
  stored:Point:=Pnt(1,2);
  function GetValue:Point;
  begin getters+=1;Result:=stored;end;
  procedure SetValue(p:Point);
  begin setters+=1;stored:=p;end;
  property Value:Point read GetValue write SetValue;
end;
var points:=Arr(Pnt(3,4));
var count:=0;
function Index:integer;
begin Inc(count);Result:=0;end;
function Delta:integer;
begin points:=Arr(Pnt(8,9));Result:=1;end;
procedure Shift(const p:Point);
begin p.Offset(1,2);Writeln(p.X,'|',p.Y);end;
begin
  points[Index()].Offset(Delta(),2);Writeln(count,'|',points[0].X,'|',points[0].Y);
  var h:=new Holder;h.Value.Offset(1,2);Writeln(h.stored.X,'|',h.stored.Y,'|',getters,'|',setters);
  var p:=Pnt(3,4);Shift(p);Writeln(p.X,'|',p.Y);
end.
