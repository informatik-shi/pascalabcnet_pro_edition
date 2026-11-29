uses System;
type Choice=class
 public procedure Pick(value:Object);begin Writeln('method|object');end;
 procedure Pick(value:IComparable);begin Writeln('method|comparable');end;
 end;
begin var first:=new Choice;var value:IComparable:=1;first.Pick(1);first.Pick(nil);first.Pick(value);end.