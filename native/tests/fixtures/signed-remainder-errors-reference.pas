program SignedRemainderReference;
begin
  var small:integer:=-MaxInt-1;var large:int64:=Int64.MinValue;var divisor:integer:=-1;
  try Writeln(small mod divisor);except on e:Exception do Writeln(e.GetType.Name);end;
  try Writeln(large mod divisor);except on e:Exception do Writeln(e.GetType.Name);end;

end.