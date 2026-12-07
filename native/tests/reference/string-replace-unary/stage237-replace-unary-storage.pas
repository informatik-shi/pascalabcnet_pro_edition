uses GraphWPF;
type Holder=class
public
  calls:=0;
  function GetValue:string;
  begin Inc(calls);Write('G');Result:=calls=1 ? 'abc' : 'bc';end;
  property Value:string read GetValue;
end;
var indices:=0;var calls:=0;var nilFirst:=true;
function Index:integer;
begin Write('I');Result:=indices;Inc(indices);end;
function Make:string;
begin
  Write('S');Inc(calls);
  if (calls=1)=nilFirst then Result:=nil else Result:='abc';
end;
function Replacement:string;
begin Write('R');Result:='x';end;
begin
  var a:=Arr('abc','bc');Writeln(a[Index()].Replace('X'),'|',indices);
  var h:=new Holder;Writeln(h.Value.Replace('X'),'|',h.calls);
  try Writeln(Make().Replace(Replacement()));
  except on e:Exception do Writeln('|',e.GetType.Name);end;
  calls:=0;nilFirst:=false;
  try Writeln(Make().Replace(Replacement()));
  except on e:Exception do Writeln('|',e.GetType.Name);end;
  Window.Close;
end.
