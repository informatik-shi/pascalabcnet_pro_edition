type G=System.Linq.IGrouping<integer,string>;
begin
  var kind:=typeof(G);var first:=kind.GetGenericArguments;first[0]:=typeof(string);
  Writeln(kind.GetGenericArguments[0].Name,'|',first[0].Name);
end.