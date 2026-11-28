program CountryInheritedConstructorCompatibility;
uses Countries;
type Derived=class(Country) public labelText:string:='tag';end;
begin
 var instance:=new Derived('A','B',17,'C');
 Writeln(instance.Название,'|',instance.Население,'|',instance.labelText);
 Writeln(instance.ToString);
end.
