program RecordInterfaceProperties;
uses System;
type ICounter=interface function ReadValue:integer;end;
Probe=record(ICounter)
 public n:integer;
 function ReadValue:integer:=n;
 function ReadNext:integer;begin n+=1;Result:=n;end;
 property Next:integer read ReadNext;
end;
begin
 var item:Probe;item.n:=10;var view:ICounter:=item;
 Writeln(view);Writeln(view.ReadValue,'|',item.n);
 var boxed:Object:=view;Writeln(boxed);Writeln(view.ReadValue,'|',item.n);
 Writeln(Arr(item,item));Writeln(item.n);
end.
