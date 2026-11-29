uses System,System.Collections.Generic;
type Always=class public function Equals(other:Object):boolean;override;begin Write('E');Result:=True;end;end;
 R=record a:Always;end;
 I=record a:Always;function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;
 RO=record a:Object;end;
 IO=record a:Object;function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;
 CounterRecord=record n:integer;function Equals(other:Object):boolean;override;begin n+=1;Result:=True;end;function GetHashCode:integer;override;begin Result:=n;end;end;
begin
 var a:R;a.a:=new Always;var b:R;Writeln('plain|',Object(a).Equals(b),'|',Object(b).Equals(a));
 var c:I;c.a:=a.a;var d:I;Writeln('inherited|',c.Equals(d),'|',d.Equals(c));
 var ao:RO;ao.a:=a.a;var bo:RO;Writeln('object|',Object(ao).Equals(bo),'|',Object(bo).Equals(ao));
 var ci:IO;ci.a:=a.a;var di:IO;Writeln('inherited-object|',ci.Equals(di),'|',di.Equals(ci));
 var firstTuple:=(c.a,1);var secondTuple:=(d.a,1);Writeln('tuple|',firstTuple.Equals(secondTuple),'|',EqualityComparer&<Always>.Default.Equals(c.a,d.a));
 var originalCounter:CounterRecord;var firstBox:RO;firstBox.a:=originalCounter;var secondBox:RO;
 Writeln('boxed-record|',Object(firstBox).Equals(secondBox),'|',firstBox.a.GetHashCode,'|',originalCounter.n);
end.