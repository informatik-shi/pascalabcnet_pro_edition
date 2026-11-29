program BigIntegerBytesOwnership;
function InputBytes:array of byte;
begin Writeln('input');Result:=new byte[2](128,0);end;
begin
  var number:=new BigInteger(InputBytes);Writeln(number);
  var bytes:=number.ToByteArray;bytes[0]:=0;Writeln(number,'|',number.ToByteArray[0]);
  var source:=new byte[2](255,0);number:=new BigInteger(source);source[0]:=0;Writeln(number);
  for var n:=-512 to 512 do begin
    number:=BigInteger(n);bytes:=number.ToByteArray;
    Write(n,':');foreach var b in bytes do Write(b,',');Writeln(new BigInteger(bytes));
  end;
end.