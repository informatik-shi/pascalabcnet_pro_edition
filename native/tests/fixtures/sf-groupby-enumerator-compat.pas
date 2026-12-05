uses SF,System.Linq;
begin
  var calls:=0;var data:=Arr(1,2,3);var groups:=data.GrBy(value->begin Inc(calls);Result:=value mod 2;end);
  Writeln('created|',calls);var cursor:=groups.GetEnumerator;Writeln('enumerator|',calls);data[0]:=8;
  Writeln(cursor.MoveNext,'|',calls,'|',cursor.Current.Key,'|',cursor.Current.ToArray);
  cursor.Dispose;Writeln('disposed|',calls);Writeln(groups.Take(0).Count,'|',calls);
end.