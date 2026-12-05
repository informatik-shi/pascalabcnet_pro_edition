program SignedRemainderValuesReference;
begin
  var small:integer:=-MaxInt-1;var large:int64:=Int64.MinValue;
  Writeln(small mod 1,'|',small mod 2,'|',small mod 3);
  Writeln(large mod 1,'|',large mod 2,'|',large mod 3);
  var first:integer:=-13;var second:integer:=5;
  Writeln(first mod second,'|',second mod first);
end.