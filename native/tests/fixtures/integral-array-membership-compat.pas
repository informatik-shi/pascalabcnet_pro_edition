begin
 var bytes:=Arr(byte(0),byte(255));var words:=Arr(word(0),word(65535));var signed:=Arr(shortint(-1),shortint(127));
 var negative:int64:=-1;var large:int64:=256;
 Writeln(negative in bytes,'|',large in bytes,'|',int64(255) in bytes);
 Writeln(int64(65536) in words,'|',int64(65535) in words);
 Writeln(int64(255) in signed,'|',negative in signed);
 var empty:array of byte:=nil;Writeln(negative in empty);
end.