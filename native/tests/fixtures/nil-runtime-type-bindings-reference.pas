program NilRuntimeTypeBindings;
uses System;
type OwnerValue=class end;
begin
 var textValue:string:=nil;var arrayValue:array of integer;var owner:OwnerValue;var descriptor:System.Type:=nil;var boxed:Object;
 try var f:()->System.Type:=textValue.GetType;except on e:Exception do Writeln(e.GetType.Name);end;
 try var f:()->System.Type:=arrayValue.GetType;except on e:Exception do Writeln(e.GetType.Name);end;
 try var f:()->System.Type:=owner.GetType;except on e:Exception do Writeln(e.GetType.Name);end;
 try var f:()->System.Type:=descriptor.GetType;except on e:Exception do Writeln(e.GetType.Name);end;
 try var f:()->System.Type:=boxed.GetType;except on e:Exception do Writeln(e.GetType.Name);end;
end.
