uses System;
type Tone=(Low,High);
 Item=class(IComparable) public function CompareTo(other:Object):integer;begin Result:=0;end;end;
 Value=record(IComparable) public function CompareTo(other:Object):integer;begin Result:=0;end;end;
procedure Pick(value:Object);begin Writeln('object');end;
procedure Pick(value:IComparable);begin Writeln('comparable');end;
procedure Other(value:IComparable);begin Writeln('comparable');end;
procedure Other(value:string);begin Writeln('string');end;
begin
 Write('integer|');Pick(1);Write('string|');Pick('text');Write('enum|');Pick(Low);Write('date|');Pick(new DateTime(2020,1,1));Write('tuple|');Pick(Tuple.Create(1));
 Write('class|');Pick(new Item);var recordValue:Value;Write('record|');Pick(recordValue);var typed:IComparable:=new Item;Write('interface|');Pick(typed);
 Write('other-integer|');Other(1);Write('other-string|');Other('text');
 Write('nil|');Pick(nil);
end.