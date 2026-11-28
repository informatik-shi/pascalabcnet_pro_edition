program CountryDefaultInheritanceCompatibility;
uses Countries;
type ImplicitDerived=class(Country)public labelText:string:='tag';end;
 ExplicitDerived=class(Country)
  constructor Create;begin inherited Create;end;
  function ReadName:string:=Название;
 end;
begin
 var first:=new ImplicitDerived;
 var second:=new ExplicitDerived;
 Writeln(first.ToString,'|',second.ToString,'|',first.labelText);
 Writeln(first.Название=nil,'|',first.Столица=nil,'|',first.Континент=nil);
 Writeln(second.ReadName='','|',second.Equals(second));
end.
