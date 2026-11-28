program ReflectionEnumPropertiesCompatibility;
uses System,System.Reflection;
type Probe=class
 public
  function ReadFlags:PropertyAttributes:=PropertyAttributes.SpecialName;
  function ReadItem(n:ParameterAttributes:=ParameterAttributes.Optional):integer:=integer(n);
  property FlagValue:PropertyAttributes read ReadFlags;
  property Item[n:ParameterAttributes]:integer read ReadItem;
 end;
begin
 var instance:=new Probe;
 var p:=typeof(Probe).GetProperty('FlagValue',typeof(PropertyAttributes));
 var value:=p.GetValue(instance);
 Writeln(p.ToString,'|',value.GetType.FullName,'|',value);
 p:=typeof(Probe).GetProperty('Item');
 var parameter:=p.GetIndexParameters[0];
 Writeln(parameter.ParameterType.FullName,'|',parameter.Attributes,'|',parameter.DefaultValue,'|',parameter.RawDefaultValue);
 Writeln(parameter.DefaultValue.GetType.FullName,'|',parameter.RawDefaultValue.GetType.FullName);
 var indices:=new Object[1];indices[0]:=4112;
 Writeln(p.GetValue(instance,indices),'|',instance.ReadItem);
 var filters:=new System.Type[1];filters[0]:=typeof(ParameterAttributes);
 Writeln(typeof(Probe).GetProperty('Item',filters)<>nil);
 Writeln(p.MemberType,'|',p.Attributes,'|',p.IsSpecialName);
end.
