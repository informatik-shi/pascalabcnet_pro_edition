uses System;
type Both=record a,b:integer;function Equals(other:Object):boolean;override;begin Result:=True;end;function GetHashCode:integer;override;begin Result:=inherited GetHashCode;end;end;
 Nested=record n:integer;function GetHashCode:integer;override;begin Write('N');Result:=17;end;end;
 Outer=record a:Nested;b:integer;function GetHashCode:integer;override;begin Result:=inherited GetHashCode;end;end;
 Doubles=record a,b:real;function GetHashCode:integer;override;begin Result:=inherited GetHashCode;end;end;
 Singles=record a:single;b:integer;end;
begin
 var a:Both;a.a:=1;a.b:=2;var h:=a.GetHashCode;a.b:=3;Writeln('equals-override|',h xor a.GetHashCode);
 var outerValue:Outer;outerValue.a.n:=1;outerValue.b:=2;h:=outerValue.GetHashCode;Writeln('|nested');
 var d:Doubles;d.a:=1;d.b:=2;h:=d.GetHashCode;d.b:=3;Writeln('doubles|',h xor d.GetHashCode);
 var s:Singles;s.a:=0.0;var t:=s;t.a:=-0.0;Writeln('single-zero|',s.Equals(t),'|',s.GetHashCode=t.GetHashCode);
end.