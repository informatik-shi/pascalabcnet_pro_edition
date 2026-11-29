program TypedFileElementsRecords;
type Item=record number:integer;end;
begin
  var data:=CreateFile&<Item>('typed-elements-records.dat');
  var value:Item;value.number:=10;data.Write(value);value.number:=20;data.Write(value);data.Close;Reset(data);
  var items:=data.Elements;Writeln(FilePos(data));
  foreach var element in items do Writeln(element.number,'|',FilePos(data));
  Writeln(items.Count,'|',FilePos(data));data.Close;data.Erase;
end.