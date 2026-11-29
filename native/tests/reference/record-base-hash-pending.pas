uses System;
type C=class public id:integer;constructor Create(n:integer);begin id:=n;end;function GetHashCode:integer;override;begin Write('H',id);Result:=id;end;end;
 R=record a,b:C;function GetHashCode:integer;override;begin Result:=inherited GetHashCode;end;end;
 S=record n:integer;a:C;function GetHashCode:integer;override;begin Result:=inherited GetHashCode;end;end;
begin
 var value:R;value.a:=new C(1);value.b:=new C(2);var h:=value.GetHashCode;Writeln('|done');
 value.a:=nil;h:=value.GetHashCode;Writeln('|nil-first');
 var scalarFirst:S;scalarFirst.n:=7;scalarFirst.a:=new C(3);h:=scalarFirst.GetHashCode;Writeln('|scalar-first');
end.