program TypedFactoriesCompatibility;
type Item=record number:integer;end;
begin
  var integers:=CreateFileInteger('typed-factory-int.dat');integers.Write(11,22,33);integers.Close;
  integers:=OpenFileInteger('typed-factory-int.dat');var triple:=integers.Read3;Writeln(triple.Item1,'|',triple.Item2,'|',triple.Item3);integers.Close;integers.Erase;
  var reals:=PABCExtensions.CreateFileReal('typed-factory-real.dat');reals.Write(1.5,-2.5);reals.Close;
  reals:=OpenFileReal('typed-factory-real.dat');var pair:=reals.Read2;Writeln(pair.Item1,'|',pair.Item2);reals.Close;reals.Erase;
  var generic:=CreateFile&<integer>('typed-factory-generic.dat',Encoding.ASCII);generic.Write(44,55);generic.Close;
  generic:=PABCExtensions.OpenFile&<integer>('typed-factory-generic.dat');Writeln(generic.Read,'|',generic.Read);generic.Close;generic.Erase;
  var records:=PABCExtensions.CreateFile&<Item>('typed-factory-record.dat');var value:Item;value.number:=66;records.Write(value);records.Close;
  records:=OpenFile&<Item>('typed-factory-record.dat',Encoding.ASCII);Writeln(records.Read.number);records.Close;records.Erase;
end.