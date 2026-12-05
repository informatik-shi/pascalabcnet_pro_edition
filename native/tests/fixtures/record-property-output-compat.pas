program RecordPropertyOutput;
uses System;
type Probe=record
 private hidden:integer;
 public shown:integer;
 constructor(value:integer);begin shown:=value;hidden:=value+100;end;
 function ReadNumber:integer;begin shown+=1;Result:=shown;end;
 property Number:integer read ReadNumber;
 property Secret:integer read hidden;
end;
HiddenPointer=record
 private address:^integer;
 public shown:integer;
 property Value:integer read shown;
end;
begin
 var item:=new Probe(1);Writeln(item,'|',item.shown);Writeln(ObjectToString(item),'|',item.shown);
 var boxed:Object:=item;Writeln(boxed,'|',item.shown);Writeln(boxed,'|',item.shown);
 Writeln(item.Number,'|',item.shown);Writeln(item,'|',item.shown);
 var hidden:HiddenPointer;hidden.shown:=7;Writeln(hidden);Writeln(Object(hidden));
end.
