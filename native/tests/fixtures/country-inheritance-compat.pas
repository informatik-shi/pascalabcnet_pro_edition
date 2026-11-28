program CountryInheritanceCompatibility;
uses Countries;
type Derived=class(Country)
 public
  labelText:string;
  constructor Create(nm,cap:string;inh:integer;cont,labelValue:string);
  begin
   inherited Create(nm,cap,inh,cont);
   labelText:=labelValue;
  end;
 end;
begin
 var instance:=new Derived('A','B',17,'C','tag');
 var countryValue:Country:=instance;
 Writeln(countryValue.Название,'|',countryValue.Население,'|',instance.labelText);
 Writeln(countryValue.Equals(instance),'|',countryValue.GetHashCode=instance.GetHashCode);
 Writeln(countryValue.ToString);
end.
