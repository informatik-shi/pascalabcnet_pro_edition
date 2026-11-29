program InterfaceObjectOverloadLookup;
uses System;
type ICalls=interface
 function ToString(value:integer):string;
 function Equals(value:integer):boolean;
 function GetType(value:integer):integer;
 function GetHashCode(value:integer):integer;
end;
OwnerValue=class(ICalls)
 public function ToString(value:integer):string:='own';
 function Equals(value:integer):boolean:=False;
 function GetType(value:integer):integer:=value+10;
 function GetHashCode(value:integer):integer:=value+20;
end;
begin
 var owner:=new OwnerValue;var view:ICalls:=owner;
 Writeln(view.ToString(1),'|',view.ToString);
 Writeln(view.Equals(1),'|',view.Equals(Object(owner)));
 Writeln(view.GetType(1),'|',view.GetType=typeof(OwnerValue));
 Writeln(view.GetHashCode(1),'|',view.GetHashCode=Object(owner).GetHashCode);
 var ownText:integer->string:=view.ToString;var rootText:()->string:=view.ToString;
 var ownEquals:integer->boolean:=view.Equals;var rootEquals:Object->boolean:=view.Equals;
 var ownType:integer->integer:=view.GetType;var rootType:()->System.Type:=view.GetType;
 var ownHash:integer->integer:=view.GetHashCode;var rootHash:()->integer:=view.GetHashCode;
 Writeln(ownText(1),'|',rootText());
 Writeln(ownEquals(1),'|',rootEquals(Object(owner)));
 Writeln(ownType(1),'|',rootType()=typeof(OwnerValue));
 Writeln(ownHash(1),'|',rootHash()=Object(owner).GetHashCode);
end.
