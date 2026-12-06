uses GraphWPF;
procedure Check(n:integer;s,oldValue,newValue:string);
begin
  Write(n,'|');
  try Writeln(s.Replace(oldValue,newValue));
  except on e:Exception do Writeln(e.GetType.Name);end;
end;
function OldValue:string;
begin Write('O');Result:='';end;
function NewValue:string;
begin Write('N');Result:='x';end;
begin
  Check(0,nil,'a','b');Check(1,'abc',nil,'b');Check(2,'abc','','b');Check(3,nil,nil,nil);
  try var s:string:=nil;var f:(string,string)->string:=s.Replace;Write('C');f('a','b');
  except on e:Exception do Writeln('capture|string|',e.GetType.Name);end;
  try var s:string:=nil;var f:(char,char)->string:=s.Replace;Write('C');f('a','b');
  except on e:Exception do Writeln('capture|char|',e.GetType.Name);end;
  try var s:string:=nil;s.Replace(OldValue(),NewValue());
  except on e:Exception do Writeln('|',e.GetType.Name);end;
  Window.Close;
end.
