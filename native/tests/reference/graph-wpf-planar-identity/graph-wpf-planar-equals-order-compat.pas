uses GraphWPF;
var current:=Vect(1,2);
var calls:=0;
var entries:=Arr(Pnt(3,4));
function Change:Vector;
begin Write('R');current.X:=9;Result:=Vect(1,2);end;
function First:Vector;
begin Write('L');Result:=current;end;
function Index:integer;
begin Inc(calls);Result:=0;end;
function Replace:Point;
begin entries:=Arr(Pnt(8,9));Result:=Pnt(3,4);end;
begin
  Writeln(current.Equals(Change()),'|',current.X);
  current:=Vect(1,2);Writeln(Vector.Equals(First(),Change()),'|',current.X);
  Writeln(entries[Index()].Equals(Replace()),'|',calls,'|',entries[0].X);
  var snapshot:Point->boolean:=entries[0].Equals;entries[0].X:=7;
  Writeln(snapshot(Pnt(8,9)),'|',snapshot(Pnt(7,9)));
Window.Close;
end.
