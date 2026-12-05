uses LinearAlgebraML;
begin
  var value:=new Vector(Arr(2,3));
  var properties:=typeof(Vector).GetProperties;
  foreach var p in properties do Writeln(p.Name,'|',p.PropertyType.Name,'|',p.CanRead,'|',p.CanWrite);
  Writeln(Object(value));
end.
