program BoxedEnumIdentity;
type E=(A,B);
begin
  var first:Object:=E.A;var aliasValue:=first;var other:Object:=E.A;
  Writeln(first=aliasValue,'|',first=other);
  var seen:=new HashSet<Object>;Writeln(seen.Add(first),'|',seen.Add(aliasValue),'|',seen.Add(other),'|',seen.Count);
end.
