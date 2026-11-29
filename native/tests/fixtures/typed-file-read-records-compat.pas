program TypedFileReadRecords;
type Item=record number:integer;weight:real;end;
var data:file of Item;
begin
  AssignFile(data,'typed-read-records.dat');Rewrite(data);
  var value:Item;value.number:=1;value.weight:=1.5;Write(data,value);
  value.number:=2;value.weight:=2.5;Write(data,value);
  value.number:=3;value.weight:=3.5;Write(data,value);CloseFile(data);
  Reset(data);var pair:=data.Read2;
  var first:=pair.Item1;first.number:=99;
  Writeln(pair.Item1.number,'|',pair.Item1.weight,'|',pair.Item2.number,'|',pair.Item2.weight,'|',FilePos(data));
  var last:=data.Read;Writeln(last.number,'|',last.weight,'|',FilePos(data));CloseFile(data);Erase(data);
end.