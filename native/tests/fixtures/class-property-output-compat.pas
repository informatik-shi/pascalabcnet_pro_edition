program ClassPropertyOutput;
uses System;
type BaseValue=class
 public head:integer:=1;
 function ReadZ:integer;begin Write('Z');head+=1;Result:=head;end;
 function ReadA:integer;begin Write('A');Result:=head+10;end;
 property ZValue:integer read ReadZ;
 property AValue:integer read ReadA;
 private property Hidden:integer read 999;
end;
DerivedValue=class(BaseValue)
 public tail:integer:=5;
 function ReadChild:integer;begin Write('C');Result:=head+tail;end;
 property ChildValue:integer read ReadChild;
 function ReadItem(index:integer):integer;begin Write('unexpected');Result:=index;end;
 property Item[index:integer]:integer read ReadItem;default;
end;
OverrideValue=class(BaseValue)
 public function ToString:string;override;begin Result:='override';end;
end;
begin
 var owner:=new DerivedValue;Writeln(owner);Writeln(Object(owner));Writeln(ObjectToString(owner));
 Writeln('state|',owner.head);Writeln('framework|',Object(owner).ToString);
 var overridden:=new OverrideValue;Writeln(overridden);Writeln(ObjectToString(overridden));
end.
