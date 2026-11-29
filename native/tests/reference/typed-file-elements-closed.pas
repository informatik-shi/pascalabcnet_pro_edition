program TypedFileElementsClosed;
begin
  var data:=CreateFileInteger('typed-elements-closed.dat');data.Close;
  try
    var items:=data.ReadElements;Writeln('created');
    var iterator:=items.GetEnumerator;Writeln('enumerator');
    iterator.MoveNext;
  except on e:Exception do Writeln(e.GetType.Name);end;
  data.Erase;
end.