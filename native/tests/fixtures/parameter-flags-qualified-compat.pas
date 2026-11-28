program ParameterFlagsQualifiedCompatibility;
uses System;
type Alias=System.Reflection.ParameterAttributes;
 Other=(One=1,Many=4112);
begin
 var value:System.Reflection.ParameterAttributes:=System.Reflection.ParameterAttributes.Optional;
 Writeln(value,'|',System.Reflection.ParameterAttributes(4112));
 Writeln(Alias.HasDefault,'|',Alias(16));
 var boxed:Object:=value;
 Writeln(System.Reflection.ParameterAttributes(boxed));
 boxed:=4112;Writeln(Alias(boxed));
 boxed:=Other.Many;Writeln(Alias(boxed));
 Writeln(System.Reflection.ParameterAttributes(value),'|',Alias(-1).ToString('X'));
 Writeln(Ord(value),'|',Succ(value),'|',Pred(value));
end.
