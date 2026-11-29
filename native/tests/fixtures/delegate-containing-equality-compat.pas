uses System;
type F=integer->integer;R=record value:F;end;
function Id(x:integer):integer;begin Result:=x;end;
begin
 var f1:F:=Id;var f2:F:=Id;var a:R;a.value:=f1;var b:R;b.value:=f2;
 Writeln('record|',a=b,'|',Object(a).Equals(b));
 var t1:=Tuple.Create(f1);var t2:=Tuple.Create(f2);Writeln('tuple|',t1=t2,'|',t1.Equals(t2));
 Writeln('literal|',(1,2)=(1,2));
end.