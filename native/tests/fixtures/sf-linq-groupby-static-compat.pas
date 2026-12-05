uses System.Linq,System.Collections.Generic;
begin
  var data:=Arr('aa','BB','ccc');
  foreach var entry in Enumerable.GroupBy(data,value->value.Length) do Writeln(entry.Key,'|',entry.ToArray);
  Writeln(System.Linq.Enumerable.GroupBy&<string,integer>(data,value->value.Length).Count);
  Writeln(Enumerable.GroupBy(data,value->value,EqualityComparer&<string>.Default).Count);
end.
