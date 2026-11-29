program TypedFileElementsCompatibility;
type IntFile=file of integer;
var data:IntFile;var calls:=0;
function InputFile:IntFile;begin calls+=1;Result:=data;end;
begin
  data:=CreateFileInteger('typed-file-elements.dat');data.Write(1,2,3,4,5);data.Close;Reset(data);
  var items:=InputFile.ReadElements;Writeln(calls,'|',FilePos(data));
  var iterator:=items.GetEnumerator;Writeln(iterator.MoveNext,'|',iterator.Current,'|',FilePos(data));
  Seek(data,3);Writeln(iterator.MoveNext,'|',iterator.Current,'|',FilePos(data));
  iterator.Dispose;Writeln(data.Read,'|',FilePos(data));
  Seek(data,0);Writeln(data.Elements.Take(2).JoinToString(','),'|',FilePos(data));
  Seek(data,0);var first:=items.GetEnumerator;var second:=items.GetEnumerator;
  Writeln(first.MoveNext,'|',first.Current,'|',second.MoveNext,'|',second.Current,'|',FilePos(data));
  Writeln(first.MoveNext,'|',first.Current,'|',FilePos(data));first.Dispose;second.Dispose;
  data.Close;data.Erase;
end.