program ShortAccessorReflectionCompatibility;
uses System;
type SmallText=string[3];
 Probe=class
 private text:SmallText;
 public
  static staticText:SmallText;
  procedure PutText(value:SmallText):=text:=value;
  function ReadItem(n:SmallText):SmallText:=n;
  function ReadConst(const n:SmallText):string:=n;
  procedure PutItem(n:SmallText;value:SmallText):=Writeln(n,'|',value);
  property MethodValue:SmallText read text write PutText;
  property ExpressionValue:SmallText read text write begin text:=value end;
  static property StaticValue:SmallText read staticText write staticText;
  property Item[n:SmallText]:SmallText read ReadItem write PutItem;
  property ConstItem[n:SmallText]:string read ReadConst;
 end;
begin
 var instance:=new Probe;
 foreach var name in Arr('MethodValue','ExpressionValue','StaticValue') do begin
  var p:=typeof(Probe).GetProperty(name);
  p.SetValue(instance,'hello');
  Writeln(name,'|',p.GetValue(instance));
  p.SetValue(instance,nil);
  Writeln(p.GetValue(instance)=nil);
 end;
 var p:=typeof(Probe).GetProperty('Item');
 var indices:=new Object[1];indices[0]:='world';
 p.SetValue(instance,'hello',indices);
 Writeln(p.GetValue(instance,indices),'|',indices[0]);
 indices[0]:=nil; p.SetValue(instance,nil,indices);
 Writeln(p.GetValue(instance,indices)=nil);
 Writeln(p.ToString,'|',p.GetIndexParameters[0].ToString);
 indices[0]:='world';
 Writeln(typeof(Probe).GetProperty('ConstItem').GetValue(instance,indices));
end.
