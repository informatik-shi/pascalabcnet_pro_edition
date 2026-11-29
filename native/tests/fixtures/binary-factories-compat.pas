program BinaryFactoriesCompatibility;
var paths:=0;var codecs:=0;
function InputName:string;begin paths+=1;Result:='binary-factory-unicode.dat';end;
function InputEncoding:Encoding;begin codecs+=1;Result:=Encoding.Unicode;end;
begin
  var writer:=CreateBinary('binary-factory-default.dat');writer.Write(123,'abc');writer.Close;
  var reader:=OpenBinary('binary-factory-default.dat');Writeln(reader.ReadInteger,'|',reader.ReadString);reader.Close;reader.Erase;
  writer:=PABCExtensions.CreateBinary(InputName,InputEncoding);writer.Write(456,'абв');writer.Close;
  reader:=PABCExtensions.OpenBinary('binary-factory-unicode.dat',Encoding.Unicode);
  Writeln(reader.ReadInteger,'|',reader.ReadString,'|',paths,'|',codecs);reader.Close;reader.Erase;
end.