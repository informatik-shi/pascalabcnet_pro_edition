program InterfaceObjectContractPriority;
uses System;
type ICalls=interface
 function GetType:string;
 function Equals(other:Object):boolean;
 function GetHashCode:integer;
end;
IProperties=interface
 property GetType:integer read;
 property GetHashCode:string read;
end;
OwnerValue=class(ICalls)
 function ICalls.GetType:string:='contract';
 function ICalls.Equals(other:Object):boolean:=False;
 function ICalls.GetHashCode:integer:=41;
end;
PropertyValue=class(IProperties)
 public property GetType:integer read 7;
 property GetHashCode:string read 'property';
end;
begin
 var owner:=new OwnerValue;var view:ICalls:=owner;
 Writeln(view.GetType,'|',view.Equals(Object(owner)),'|',view.GetHashCode);
 var name:()->string:=view.GetType;var eq:Object->boolean:=view.Equals;var hash:()->integer:=view.GetHashCode;
 Writeln(name(),'|',eq(Object(owner)),'|',hash());
 var properties:IProperties:=new PropertyValue;Writeln(properties.GetType,'|',properties.GetHashCode);
end.
