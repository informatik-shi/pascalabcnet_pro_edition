program PropertyFlagsCompatibility;
uses System,System.Reflection,Countries;
type Probe=class
 public
  x:integer;
  function ReadItem(n:integer):integer:=n;
  property Value:integer read x write x;
  property Item[n:integer]:integer read ReadItem;default;
  static property SharedValue:integer read 9;
 end;
begin
 foreach var flag in Arr(MemberTypes.Constructor,MemberTypes.Event,MemberTypes.Field,MemberTypes.Method,
  MemberTypes.Property,MemberTypes.TypeInfo,MemberTypes.Custom,MemberTypes.NestedType,MemberTypes.All) do
  Writeln(flag,'|',integer(flag),'|',flag.ToString('X'));
 foreach var flag in Arr(PropertyAttributes.None,PropertyAttributes.SpecialName,PropertyAttributes.RTSpecialName,
  PropertyAttributes.HasDefault,PropertyAttributes.Reserved2,PropertyAttributes.Reserved3,
  PropertyAttributes.Reserved4,PropertyAttributes.ReservedMask) do
  Writeln(flag,'|',integer(flag),'|',flag.ToString('X'));
 Writeln(typeof(MemberTypes).FullName,'|',typeof(PropertyAttributes).FullName);
 foreach var p in typeof(Probe).GetProperties do begin
  var member:MemberInfo:=p;
  var kind:MemberTypes:=member.MemberType;
  var flags:PropertyAttributes:=p.Attributes;
  Writeln(member.Name,'|',kind,'|',p.MemberType,'|',flags,'|',p.IsSpecialName);
  Writeln(kind.HasFlag(MemberTypes.Property),'|',flags.HasFlag(PropertyAttributes.SpecialName));
 end;
 var countryProperty:=typeof(Country).GetProperty('Название');
 Writeln(countryProperty.MemberType,'|',countryProperty.Attributes,'|',countryProperty.IsSpecialName,'|',countryProperty.GetCustomAttributes(False).Length);
end.
