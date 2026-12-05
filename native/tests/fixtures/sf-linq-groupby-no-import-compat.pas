begin
  var groups:=Arr('aa','BB','ccc').GroupBy(value->value.Length);
  foreach var entry in groups do Writeln(entry.Key,'|',entry.JoinToString(','));
end.
