program ScalarMethodValues;
begin
  var number:=12;var formatValue:string->string:=number.ToString;
  number:=99;Writeln(formatValue('D3'));
  var big:=128bi;var bigFormat:string->string:=big.ToString;
  big:=-1;Writeln(bigFormat('X'));
  var bytes:()->array of byte:=big.ToByteArray;
  big:=256;foreach var b in bytes() do Write(b,' ');Writeln;
end.