program RecordDefaultText;
type PlainValue=record public n:integer;end;
WithMethod=record
 public n:integer;function ReadValue:integer:=n;
end;
PointerValue=record public data:^integer;end;
begin
 var plain:PlainValue;var another:WithMethod;var pointer:PointerValue;
 Writeln(plain.ToString,'|',another.ToString,'|',pointer.ToString);
 var saved:()->string:=plain.ToString;
 plain.n:=9;Writeln(saved());
end.
