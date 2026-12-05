uses SF,System.Linq;
begin
  var calls:=0;var data:=Arr(3,2,1,4,5);
  var groups:=data.GroupBy(value->begin Inc(calls);Result:=value mod 2;end);
  Writeln('created|',calls);data[0]:=7;
  var saved:System.Linq.IGrouping<integer,integer>;
  foreach var entry in groups do begin if saved=nil then saved:=entry;Writeln(entry.Key,'|',entry.ToArray);end;
  Writeln('first|',calls);data[0]:=6;
  foreach var entry in groups do Writeln(entry.Key,'|',entry.ToArray);
  Writeln('second|',calls,'|',saved.Key,'|',saved.ToArray);
  var missing:string:=nil;var words:=Arr('aa',missing,'BB',missing,'aa');
  foreach var entry in words.GroupBy(value->value) do Writeln(entry.Key=nil,'|',entry.Key,'|',entry.Count);
  var empty:=new integer[0];Writeln(empty.GroupBy(value->value).Count);
end.