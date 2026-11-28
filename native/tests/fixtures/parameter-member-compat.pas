program ParameterMemberCompatibility;
uses System,System.Reflection,Countries;
type
 Probe=class
 public
  function ReadNumber(IndexValue:integer):integer:=IndexValue;
  procedure WriteNumber(IndexValue:integer;value:integer):=exit;
  static function ReadShared(IndexValue:integer):integer:=IndexValue;
  [Att(7)]
  property Number[position:integer]:integer read ReadNumber;
  property Target[position:integer]:integer write WriteNumber;
  static property Shared[position:integer]:integer read ReadShared;
 end;
 ChildProbe=class(Probe)end;
procedure Report(propertyInfo:PropertyInfo);
begin
 var parameter:=propertyInfo.GetIndexParameters[0];
 var member:MemberInfo:=parameter.Member;
 Writeln(member.Name,'|',member.DeclaringType.Name,'|',member.ReflectedType.Name);
 Writeln(member.ToString);
 Writeln(member);
 Writeln(member.GetType.FullName,'|',member.GetType.BaseType.FullName,'|',member.GetType.BaseType.BaseType.FullName);
 Writeln(member=propertyInfo);
 var propertyAgain:=System.Reflection.PropertyInfo(member);
 Writeln(propertyAgain.GetIndexParameters[0]=parameter);
 Writeln(member.GetCustomAttributes(False).Length,'|',member.IsDefined(typeof(Att),False));
 var boxed:Object:=member;
 Writeln(boxed.GetType.FullName);
end;
begin
 Report(typeof(Probe).GetProperty('Number'));
 Report(typeof(Probe).GetProperty('Target'));
 Report(typeof(Probe).GetProperty('Shared'));
 Report(typeof(ChildProbe).GetProperty('Number'));
 Writeln(typeof(PropertyInfo).BaseType.FullName,'|',typeof(MemberInfo).BaseType.FullName);
 var noMember:MemberInfo;
 Writeln(noMember=nil);
 var handle:=typeof(Probe).GetProperty('Number');
 var parent:MemberInfo:=handle;
 Writeln(PropertyInfo(parent)=handle);
 var boxed:Object:=parent;
 Writeln(PropertyInfo(boxed)=handle);
 var qualified:=System.Reflection.MemberInfo(handle);
 Writeln(qualified=handle);
 var empty:=PropertyInfo(noMember);
 Writeln(empty=nil);
end.
