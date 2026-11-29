uses System;
type Secret=class
 private constructor Create(value:integer);begin Writeln('private|',value);end;
 public constructor Create(value:Object);begin Writeln('public');end;
 static function Make:Secret;begin Result:=new Secret(1);end;
 end;
begin var outside:=new Secret(1);var inside:=Secret.Make;end.