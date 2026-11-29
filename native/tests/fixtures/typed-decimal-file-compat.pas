program TypedDecimalFileCompatibility;
begin
  var data:=CreateFile&<decimal>('typed-decimal-layout.dat');data.Write(decimal.Parse('123.45'),decimal.Parse('-0.001'));data.Close;
  var raw:=OpenBinary('typed-decimal-layout.dat');foreach var b in raw.ReadBytes(32) do Write(b,' ');Writeln;raw.Close;
  data:=OpenFile&<decimal>('typed-decimal-layout.dat');Writeln(data.Read,'|',data.Read,'|',FilePos(data));data.Close;data.Erase;
end.