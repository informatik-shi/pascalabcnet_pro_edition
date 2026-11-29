uses System;
type Choice=class
 public constructor Create(value:Object);begin Writeln('ctor|object');end;
 constructor Create(value:IComparable);begin Writeln('ctor|comparable');end;
 procedure Pick(value:Object);begin Writeln('method|object');end;
 procedure Pick(value:IComparable);begin Writeln('method|comparable');end;
 end;
begin var first:=new Choice(1);var value:IComparable:=1;var second:=new Choice(value);first.Pick(1);first.Pick(nil);end.