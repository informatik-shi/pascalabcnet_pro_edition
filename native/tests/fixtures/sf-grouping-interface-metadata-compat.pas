uses System.Linq,System.Collections.Generic;
type G=IGrouping<integer,string>;
function GetKey(value:G):integer:=value.Key;
begin
  var kind:=typeof(G);Writeln(kind.Name,'|',kind.Namespace,'|',kind.IsInterface,'|',kind.IsGenericType);
  Writeln(TypeToTypeName(kind));Writeln(kind.GetGenericArguments.Length,'|',kind.GetGenericArguments[0].Name,'|',kind.GetGenericArguments[1].Name);
  var properties:=kind.GetProperties;Writeln(properties.Length,'|',properties[0].Name,'|',properties[0].PropertyType.Name,'|',properties[0].CanRead,'|',properties[0].CanWrite);
  var missing:G;var items:IEnumerable<string>:=missing;Writeln(missing=nil,'|',items=nil);
end.