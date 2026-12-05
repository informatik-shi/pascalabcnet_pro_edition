uses SF;
type Holder=class
public procedure __InitModule__;begin Write('I');end;
procedure __FinalizeModule__;begin Write('F');end;
end;
begin
  var SF:=new Holder;SF.__InitModule__;SF.__FinalizeModule__;Writeln;
  var first:()->():=SF.__InitModule__;var again:()->():=SF.__InitModule__;
  Writeln(first=again);first;Writeln;
end.
