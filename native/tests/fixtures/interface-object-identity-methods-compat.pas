program InterfaceObjectIdentityMethods;
uses System;
type IValue=interface function ReadValue:integer;end;
CounterValue=record(IValue)
 public n:integer;
 function ReadValue:integer:=n;
 function Equals(other:Object):boolean;override;begin n+=1;Result:=other=nil;end;
 function GetHashCode:integer;override;begin n+=1;Result:=n;end;
end;
OwnerValue=class(IValue)
 public function ReadValue:integer:=7;
 function Equals(other:Object):boolean;override;begin Result:=other=nil;end;
 function GetHashCode:integer;override;begin Result:=19;end;
end;
begin
 var item:CounterValue;item.n:=10;var view:IValue:=item;
 Writeln(view.Equals(nil),'|',view.GetHashCode,'|',view.ReadValue,'|',item.n);
 var savedEquals:Object->boolean:=view.Equals;var savedHash:()->integer:=view.GetHashCode;
 Writeln(savedEquals(nil),'|',savedHash(),'|',view.ReadValue,'|',item.n);
 Writeln(view.GetType=typeof(CounterValue));
 var savedType:()->System.Type:=view.GetType;Writeln(savedType()=typeof(CounterValue));
 var owner:IValue:=new OwnerValue;Writeln(owner.Equals(nil),'|',owner.GetHashCode);
 var ownerEquals:Object->boolean:=owner.Equals;var ownerHash:()->integer:=owner.GetHashCode;
 Writeln(ownerEquals(nil),'|',ownerHash());
end.
