uses SF,System.Linq;
begin
  var groups:=Arr('aa','BB','ccc').GrBy(value->value.Length);var entry:=groups.First;var kind:=entry.GetType;
  var keyProperty:=kind.GetProperty('Key');Writeln(kind.GetProperties.Length,'|',keyProperty.Name,'|',keyProperty.PropertyType.Name);
  Writeln(keyProperty.DeclaringType=kind,'|',keyProperty.ReflectedType=kind,'|',keyProperty.CanRead,'|',keyProperty.CanWrite);
  Writeln(integer(keyProperty.GetValue(entry)),'|',keyProperty.GetIndexParameters.Length,'|',keyProperty.ToString);
  Writeln(kind.AssemblyQualifiedName);
  var arrayKind:=groups.ToArray.GetType;Writeln(arrayKind.Name,'|',arrayKind.IsGenericType,'|',arrayKind.GetGenericArguments.Length);
  foreach var argument in arrayKind.GetGenericArguments do Write(argument.Name,';');Writeln;
end.