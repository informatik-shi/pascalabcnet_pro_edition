uses GraphWPF;
var calls:=0;var current:='abc';
function Make:string;
begin Inc(calls);Write('S');Result:=calls=1 ? 'abc' : 'bc';end;
function Replacement:string;
begin Write('R');current:='new';Result:='X';end;
begin
  Writeln('abc'.Replace('X'));
  Writeln(Make().Replace('X'),'|',calls);
  Writeln(current.Replace(Replacement()),'|',current);
  Writeln('[','abc'.Replace(nil),']');
  try Writeln(''.Replace('X'));except on e:Exception do Writeln(e.GetType.Name);end;
  Window.Close;
end.
