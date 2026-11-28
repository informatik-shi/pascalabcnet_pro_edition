uses System;
type Probe=class
public
 function ReadText(IndexValue:string[3]:='hello'):string:=IndexValue;
 property Item[n:string[3]]:string read ReadText;
end;
begin
 var p:=typeof(Probe).GetProperty('Item').GetIndexParameters[0];
 Writeln(p.ParameterType.FullName,'|',p.IsOptional,'|',p.HasDefaultValue);
 Writeln(p.DefaultValue.GetType.Name,'|',p.DefaultValue.ToString);
 Writeln(p.ParameterType=typeof(string));
 var instance:=new Probe;Writeln(instance.ReadText);
end.
