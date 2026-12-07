uses GraphWPF;
type Holder=class
public
  calls:=0;
  function GetValue:string;
  begin Inc(calls);Write('G');Result:=calls=1 ? 'abc' : 'bc';end;
  property Value:string read GetValue;
end;
var calls:=0;var indices:=0;var current:='abc';
function Make:string;
begin Inc(calls);Write('S');Result:=calls=1 ? 'abc' : 'bc';end;
function Replacement:string;
begin Write('R');current:='new';Result:='X';end;
function Index:integer;
begin Write('I');Result:=indices;Inc(indices);end;
begin
  Writeln('abc'.Replace('X'));
  Writeln(Make().Replace('X'),'|',calls);
  Writeln(current.Replace(Replacement()),'|',current);
  Writeln('[','abc'.Replace(nil),']');
  var a:=Arr('abc','bc');Writeln(a[Index()].Replace('X'),'|',indices);
  var h:=new Holder;Writeln(h.Value.Replace('X'),'|',h.calls);
  var s:='abc';Writeln(s.Replace('xy'));
  s:='abc'.Replace(#0);Writeln(s.Length,'|',Ord(s[1]));
Window.Close;
end.
