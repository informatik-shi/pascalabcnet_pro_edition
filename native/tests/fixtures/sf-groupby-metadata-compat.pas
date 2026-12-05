uses SF,System.Linq;
procedure Inspect(kind:System.Type);
begin
  Writeln(kind.Name,'|',kind.Namespace,'|',kind.IsGenericType,'|',kind.IsClass);
  Writeln(kind.FullName);Writeln(TypeToTypeName(kind));
  var arguments:=kind.GetGenericArguments;Write(arguments.Length);foreach var argument in arguments do Write('|',argument.Name);Writeln;
end;
begin
  var groups:=Arr('aa','BB','cc').GrBy(value->value.Length);Inspect(groups.GetType);
  var entry:=groups.First;Inspect(entry.GetType);
  var outer:=groups.GetEnumerator;Inspect(outer.GetType);
  var elements:System.Collections.Generic.IEnumerable<string>:=entry;var inner:=elements.GetEnumerator;Inspect(inner.GetType);
end.