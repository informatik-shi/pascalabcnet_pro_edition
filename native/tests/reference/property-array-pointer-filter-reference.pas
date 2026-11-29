uses System;
type PointerValue=^integer;PointerList=array of PointerValue;
 Probe=class public function ReadValue(a:array of Object):integer:=1;property Item[a:array of Object]:integer read ReadValue;end;
begin Writeln(typeof(PointerValue).IsClass,'|',typeof(PointerValue).IsPointer,'|',typeof(Probe).GetProperty('Item',Arr(typeof(PointerList)))<>nil);end.