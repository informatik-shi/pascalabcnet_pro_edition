program ParameterAttributesCompatibility;
uses System,System.Reflection,System.Runtime.InteropServices,Countries;
type Probe=class
public
 function ReadPlain(IndexValue:integer):integer:=IndexValue;
 function ReadOptional(IndexValue:integer:=7):integer:=IndexValue;
 property Plain[n:integer]:integer read ReadPlain;
 property WithDefault[n:integer]:integer read ReadOptional;
end;
begin
 foreach var p in typeof(Probe).GetProperties do begin
  var parameter:=p.GetIndexParameters[0];
  var attributes:=parameter.GetCustomAttributes(False);
  Writeln(p.Name,'|',attributes.Length,'|',attributes.GetType.FullName);
  Writeln(parameter.GetCustomAttributes(typeof(Attribute),True).Length,'|',parameter.GetCustomAttributes(typeof(OptionalAttribute),False).Length,'|',parameter.GetCustomAttributes(typeof(Att),False).Length,'|',parameter.GetCustomAttributes(typeof(integer),False).Length);
  Writeln(parameter.IsDefined(typeof(OptionalAttribute),False),'|',parameter.IsDefined(typeof(Attribute),True),'|',parameter.IsDefined(typeof(Att),False));
  foreach var entry in attributes do begin
   var a:=OptionalAttribute(entry);
   Writeln(a.GetType.FullName,'|',a.GetType.BaseType.FullName);
   Writeln(a.ToString);
   Writeln(a);
   Writeln(a.Equals(new OptionalAttribute),'|',a.Equals(nil),'|',a.Equals(new Att(1)));
   Writeln(a.Match(new OptionalAttribute),'|',a.IsDefaultAttribute);
   Writeln(a.TypeId=typeof(OptionalAttribute),'|',typeof(OptionalAttribute)=a.TypeId,'|',a.TypeId<>typeof(integer),'|',a.TypeId.GetType.FullName);
   Writeln(a.GetHashCode=(new OptionalAttribute).GetHashCode);
   Writeln(a=OptionalAttribute(parameter.GetCustomAttributes(False)[0]));
  end;
  var second:=parameter.GetCustomAttributes(False);
  Writeln(attributes=second);
 end;
end.
