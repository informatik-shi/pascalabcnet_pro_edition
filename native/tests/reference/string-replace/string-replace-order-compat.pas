uses GraphWPF;
var current:='aaab';var calls:=0;
function Make:string;
begin Write('S');Inc(calls);Result:=current;end;
function OldValue:string;
begin Write('O');current:='new';Result:='aa';end;
function NewValue:string;
begin Write('N');Result:='x';end;
begin
  Writeln(Make().Replace(OldValue(),NewValue()),'|',current,'|',calls);
  current:='aaab';Writeln(current.Replace(OldValue(),NewValue()),'|',current);
Window.Close;
end.
