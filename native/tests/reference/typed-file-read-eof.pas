program TypedFileReadValues;
type IntFile=file of integer;
var data:IntFile;
var calls:=0;
function InputFile:IntFile;begin calls+=1;Result:=data;end;
begin
  AssignFile(data,'typed-read-values.dat');Rewrite(data);Write(data,10,20,30,40,50,60,70);CloseFile(data);
  Reset(data);Writeln(data.Read,'|',FilePos(data));
  var pair:=InputFile.Read2;Writeln(pair.Item1,'|',pair.Item2,'|',calls,'|',FilePos(data));
  var triple:=data.Read3;Writeln(triple.Item1,'|',triple.Item2,'|',triple.Item3,'|',FilePos(data));
  Writeln(data.Read,'|',FilePos(data));
  Seek(data,6);
  try var incomplete:=data.Read2;except Writeln('partial|',FilePos(data));end;
  CloseFile(data);Erase(data);
end.