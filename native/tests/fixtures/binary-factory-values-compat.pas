program BinaryFactoryValues;
begin
  var create:string->file:=CreateBinary;
  var createWithEncoding:(string,Encoding)->file:=PABCExtensions.CreateBinary;
  var open:(string,Encoding)->file:=PABCExtensions.OpenBinary;
  var openDefault:string->file:=OpenBinary;
  var writer:=create('binary-factory-values.dat');writer.Write(789);writer.Close;
  var reader:=open('binary-factory-values.dat',Encoding.UTF8);Writeln(reader.ReadInteger);reader.Close;reader.Erase;
  DefaultEncoding:=Encoding.Unicode;
  writer:=create('binary-factory-default-change.dat');writer.Write('абв');writer.Close;
  DefaultEncoding:=Encoding.ASCII;
  reader:=open('binary-factory-default-change.dat',Encoding.Unicode);Writeln(reader.ReadString);reader.Close;reader.Erase;
  writer:=createWithEncoding('binary-factory-explicit.dat',Encoding.Unicode);writer.Write('ГД');writer.Close;
  DefaultEncoding:=Encoding.Unicode;
  reader:=openDefault('binary-factory-explicit.dat');Writeln(reader.ReadString);reader.Close;reader.Erase;
end.