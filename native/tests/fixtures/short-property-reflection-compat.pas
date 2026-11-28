program ShortPropertyReflectionCompatibility;
uses System;
type SmallText=string[3];
 Probe=class
 private text:SmallText;
 public
  function ReadIndex(n:SmallText):string:=n;
  property TextValue:SmallText read text write text;
  property Item[n:SmallText]:string read ReadIndex;
 end;
 BaseProbe=class public property Hidden:SmallText read 'one';end;
 ChildProbe=class(BaseProbe)public property Hidden:shortstring read 'two';end;
begin
 var instance:=new Probe;
 var p:=typeof(Probe).GetProperty('TextValue');
 Writeln(p.PropertyType=typeof(string),'|',p.ToString);
 Writeln(typeof(Probe).GetProperty('TextValue',typeof(string))<>nil);
 p.SetValue(instance,'hello');
 var value:=p.GetValue(instance);
 Writeln(value.GetType.FullName,'|',value,'|',instance.TextValue);
 var filter:=new System.Type[1];filter[0]:=typeof(string);
 Writeln(typeof(Probe).GetProperty('Item',filter)<>nil);
 var indices:=new Object[1];indices[0]:='hello';
 Writeln(typeof(Probe).GetProperty('Item').GetValue(instance,indices));
 Writeln(instance.ReadIndex('hello'));
 foreach var propertyInfo in typeof(ChildProbe).GetProperties do Writeln(propertyInfo.ToString,'|',propertyInfo.DeclaringType.Name);
 Writeln(typeof(ChildProbe).GetProperty('Hidden').DeclaringType.Name);
end.
