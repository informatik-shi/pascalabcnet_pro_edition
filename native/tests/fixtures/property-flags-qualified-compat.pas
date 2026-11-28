program PropertyFlagsQualifiedCompatibility;
uses System;
type Kind=System.Reflection.MemberTypes;
 Flags=System.Reflection.PropertyAttributes;
begin
 Writeln(Kind(17),'|',Flags(1536),'|',Kind.All.HasFlag(Kind.Custom));
 var boxed:Object:=integer(16);Writeln(Kind(boxed),'|',Flags(boxed));
 boxed:=System.Reflection.ParameterAttributes.Optional;Writeln(Kind(boxed),'|',Flags(boxed));
 Writeln(Kind(17).ToString('F'),'|',Flags(1536).ToString('F'));
 Writeln(Kind(0),'|',Flags(0),'|',Kind(-1).ToString('X'));
 Writeln(typeof(Kind).Namespace,'|',typeof(Flags).Namespace);
end.
