program ReflectionEnumEdgesCompatibility;
uses System;
type
 Shade=(ShadeRed,ShadeGreen);
 OtherShade=(OtherRed,OtherGreen);
 Probe=class
 public
  stored:Shade;
  function ReadShade(IndexValue:Shade):Shade:=IndexValue;
  function ReadInteger(IndexValue:integer):integer:=IndexValue;
  function ReadInt64(IndexValue:int64):int64:=IndexValue;
  function ReadReal(IndexValue:real):real:=IndexValue;
  property Value:Shade read stored write stored;
  property Indexed[position:Shade]:Shade read ReadShade;
  property IntegerValue[position:integer]:integer read ReadInteger;
  property WideValue[position:int64]:int64 read ReadInt64;
  property RealValue[position:real]:real read ReadReal;
 end;
begin
 var instance:=new Probe;
 var target:=typeof(Probe).GetProperty('Value');
 target.SetValue(instance,-2147483648);
 Writeln(Ord(instance.stored),'|',target.GetValue(instance).GetType.Name);
 target.SetValue(instance,2147483647);
 Writeln(Ord(instance.stored));
 target.SetValue(instance,char(65535));
 Writeln(Ord(instance.stored));
 target.SetValue(instance,OtherGreen);
 Writeln(Ord(instance.stored),'|',target.GetValue(instance).GetType.Name);
 target.SetValue(instance,nil);
 Writeln(Ord(instance.stored));
 var indices:=new Object[1];
 indices[0]:=-7;
 var item:=typeof(Probe).GetProperty('Indexed').GetValue(instance,indices);
 Writeln(Ord(Shade(item)),'|',item.GetType.Name,'|',indices[0].GetType.Name);
 indices[0]:=Shade(-2147483648);
 Writeln(typeof(Probe).GetProperty('IntegerValue').GetValue(instance,indices));
 Writeln(typeof(Probe).GetProperty('WideValue').GetValue(instance,indices));
 Writeln(int64(real(typeof(Probe).GetProperty('RealValue').GetValue(instance,indices))));
 indices[0]:=OtherShade(42);
 Writeln(Ord(Shade(typeof(Probe).GetProperty('Indexed').GetValue(instance,indices))));
 Writeln(indices[0].GetType.Name);
end.
