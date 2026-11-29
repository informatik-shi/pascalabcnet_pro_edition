program NilObjectMethodBindings;
uses System;
type IValue=interface end;
OwnerValue=class public function ReadValue:integer:=1;end;
begin
 var view:IValue;var owner:OwnerValue;
 try var f:()->System.Type:=view.GetType;except on e:Exception do Writeln(e.GetType.Name);end;
 try var f:()->System.Type:=owner.GetType;except on e:Exception do Writeln(e.GetType.Name);end;
 try var f:()->string:=view.ToString;except on e:Exception do Writeln(e.GetType.Name);end;
 try var f:Object->boolean:=view.Equals;except on e:Exception do Writeln(e.GetType.Name);end;
 try var f:()->integer:=view.GetHashCode;except on e:Exception do Writeln(e.GetType.Name);end;
 try var f:()->integer:=owner.ReadValue;except on e:Exception do Writeln(e.GetType.Name);end;
end.
