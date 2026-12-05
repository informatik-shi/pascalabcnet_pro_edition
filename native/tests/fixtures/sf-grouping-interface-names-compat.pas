uses System.Linq,System.Collections.Generic;
type G=System.Linq.IGrouping<string,List<integer>>;
begin
  var kind:=typeof(G);Writeln(kind.FullName);Writeln(kind.AssemblyQualifiedName);
  Writeln(TypeToTypeName(kind));var args:=kind.GetGenericArguments;Writeln(args[0].Name,'|',args[1].Name,'|',args[1].IsGenericType);
  var key:=kind.GetProperty('Key');Writeln(key.DeclaringType=kind,'|',key.ReflectedType=kind,'|',key.GetIndexParameters.Length,'|',key.ToString);
end.