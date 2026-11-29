uses System,System.Collections.Generic;
type NI=record i:integer;end;NF=record a:single;end;NP=record a:single;b:byte;end;
 NX=record i:integer;function Equals(other:Object):boolean;override;begin Write('E');Result:=True;end;end;
 O0=record n:NI;a:single;end;I0=record n:NI;a:single;function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;
 O1=record n:NF;a:single;end;I1=record n:NF;a:single;function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;
 O2=record n:NP;a:single;end;I2=record n:NP;a:single;function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;
 O3=record n:NX;a:single;end;I3=record n:NX;a:single;function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;
begin
 var a0:O0;var b0:=a0;b0.a:=-a0.a;var c0:I0;var d0:=c0;d0.a:=-c0.a;Writeln('0|',Object(a0).Equals(b0),'|',EqualityComparer&<O0>.Default.Equals(a0,b0),'|',c0.Equals(d0));
 var a1:O1;var b1:=a1;b1.a:=-a1.a;var c1:I1;var d1:=c1;d1.a:=-c1.a;Writeln('1|',Object(a1).Equals(b1),'|',EqualityComparer&<O1>.Default.Equals(a1,b1),'|',c1.Equals(d1));
 var a2:O2;var b2:=a2;b2.a:=-a2.a;var c2:I2;var d2:=c2;d2.a:=-c2.a;Writeln('2|',Object(a2).Equals(b2),'|',EqualityComparer&<O2>.Default.Equals(a2,b2),'|',c2.Equals(d2));
 var a3:O3;var b3:=a3;b3.a:=-a3.a;b3.n.i:=1;var c3:I3;var d3:=c3;d3.a:=-c3.a;d3.n.i:=1;Writeln('3|',Object(a3).Equals(b3),'|',EqualityComparer&<O3>.Default.Equals(a3,b3),'|',c3.Equals(d3));
end.