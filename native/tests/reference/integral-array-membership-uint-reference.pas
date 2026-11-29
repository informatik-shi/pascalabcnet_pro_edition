begin
 var u:uint64:=uint64.MaxValue;var signed:=Arr(shortint(-1));var longs:=Arr(int64(-1));var unsigned:=Arr(uint64.MaxValue);
 Writeln(u in unsigned);
 var empty:array of byte:=nil;
 try Writeln(int64(1) in empty);except on e:Exception do Writeln(e.GetType.Name);end;
end.