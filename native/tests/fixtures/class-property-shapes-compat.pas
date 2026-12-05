program ClassPropertyShapes;
uses System;
type Payload=record n:integer;end;
BaseValue=class
 public function ReadNumber:integer;virtual;begin Write('B');Result:=1;end;
 property Number:integer read ReadNumber;
end;
DerivedValue=class(BaseValue)
 private function ReadData:Payload;begin Result.n:=7;end;
 procedure SetSink(value:integer);begin Write('unexpected');end;
 public field:integer:=3;
 function ReadNumber:integer;override;begin Write('D');Result:=field;field+=1;end;
 property Data:Payload read ReadData;
 property Sink:integer write SetSink;
end;
CycleValue=class
 public n:integer:=4;
 function ReadLink:CycleValue:=Self;
 property Link:CycleValue read ReadLink;
end;
begin
 var owner:=new DerivedValue;Writeln(owner);Writeln(Arr(owner,owner));Writeln('state|',owner.field);
 var cyclic:=new CycleValue;Writeln(cyclic);Writeln(Object(cyclic));
end.
