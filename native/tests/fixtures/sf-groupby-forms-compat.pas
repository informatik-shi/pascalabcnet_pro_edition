uses SF,System.Linq;
begin
  var data:=Arr(1,2,3);var selector:integer->integer:=x->x mod 2;
  Writeln(data.GrBy&<integer,integer>(selector).Count);
  foreach var entry in data.GrBy&<integer,real>(value->value mod 2) do Writeln(entry.Key,'|',entry.Count);

end.