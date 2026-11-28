program ParameterFlagsCompatibility;
uses System,System.Reflection;
type Probe=class
 public
  function Plain(n:integer):integer:=n;
  function ConstantValue(n:integer:=7):integer:=n;
  function DynamicValue(n:integer:=Ord('A')):integer:=n;
  property PlainItem[n:integer]:integer read Plain;
  property ConstantItem[n:integer]:integer read ConstantValue;
  property DynamicItem[n:integer]:integer read DynamicValue;
 end;
begin
 foreach var flag in Arr(ParameterAttributes.None,ParameterAttributes.In,ParameterAttributes.Out,
  ParameterAttributes.Lcid,ParameterAttributes.Retval,ParameterAttributes.Optional,
  ParameterAttributes.HasDefault,ParameterAttributes.HasFieldMarshal,ParameterAttributes.Reserved3,
  ParameterAttributes.Reserved4,ParameterAttributes.ReservedMask) do begin
  Writeln(flag.ToString,'|',integer(flag),'|',flag.ToString('X'));
 end;
 Writeln(typeof(ParameterAttributes).FullName,'|',typeof(ParameterAttributes).Namespace);
 foreach var name in Arr('PlainItem','ConstantItem','DynamicItem') do begin
  var parameter:=typeof(Probe).GetProperty(name).GetIndexParameters[0];
  var flags:ParameterAttributes:=parameter.Attributes;
  Writeln(name,'|',flags,'|',integer(flags),'|',parameter.IsRetval);
  Writeln(flags.HasFlag(ParameterAttributes.Optional),'|',flags.HasFlag(ParameterAttributes.HasDefault),'|',flags.HasFlag(ParameterAttributes.None));
  Writeln(flags and ParameterAttributes.Optional,'|',flags or ParameterAttributes.In,'|',flags xor ParameterAttributes.Optional);
  Writeln(flags.ToString('D'),'|',flags.ToString('X'),'|',flags.ToString('F'));
  var boxed:Object:=flags;Writeln(boxed.GetType.FullName,'|',ParameterAttributes(boxed)=flags);
 end;
end.
