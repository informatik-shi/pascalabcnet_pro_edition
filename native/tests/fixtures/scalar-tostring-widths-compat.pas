program ScalarWidthsCompatibility;
begin
  Writeln(byte(255).ToString('X'),'|',shortint(-1).ToString('X'));
  Writeln(word(65535).ToString('X'),'|',smallint(-1).ToString('X'));
  var unsignedValue:longword:=4294967295;
  Writeln(unsignedValue.ToString('X'),'|',integer(-1).ToString('X'));
  var signed64:int64:=int64.MinValue;var unsigned64:uint64:=uint64.MaxValue;
  Writeln(signed64.ToString('X'),'|',unsigned64.ToString('X'));
  Writeln(unsignedValue.ToString('D12'),'|',unsigned64.ToString('D'));
  var singleValue:single:=-12.5;
  Writeln(singleValue.ToString('F2'),'|',singleValue.ToString('E2'));
  var formatInfo:=NumberFormat('::','_');
  Writeln(unsignedValue.ToString('N0',formatInfo));
end.
