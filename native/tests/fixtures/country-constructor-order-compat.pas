program CountryConstructorOrderCompatibility;
uses Countries;
function Mark(s:string):string;
begin Write(s);Result:=s end;
type Mid=class(Country)
 public
  labelText:string:=Mark('F');
  constructor Create;
  begin inherited Create(Mark('N'),'B',17,'C');Write('M') end;
  function ToString:string;override:=inherited ToString+'!';
 end;
 Final=class(Mid)
 public
  tail:string:=Mark('D');
  constructor Create;
  begin inherited Create;Write('E') end;
 end;
begin
 var instance:=new Final;Writeln;
 var countryValue:Country:=instance;
 Writeln(instance.Название,'|',instance.labelText,'|',instance.tail);
 Writeln(countryValue.ToString,'|',Object(instance).ToString);
 Writeln(countryValue.Equals(instance),'|',countryValue.GetHashCode=instance.GetHashCode);
 var p:=typeof(Final).GetProperty('Название');
 Writeln(p.GetValue(instance),'|',p.DeclaringType.FullName,'|',p.ReflectedType.Name);
end.
