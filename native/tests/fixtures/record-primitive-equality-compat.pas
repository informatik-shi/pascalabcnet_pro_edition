uses System,System.Collections.Generic;
type T0=record a:single; end;I0=record a:single; function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;
T1=record a:real; end;I1=record a:real; function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;
T2=record a:single;b:integer; end;I2=record a:single;b:integer; function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;
T3=record a:real;b:integer; end;I3=record a:real;b:integer; function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;
T4=record a:single;b:byte; end;I4=record a:single;b:byte; function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;
T5=record b:byte;a:single; end;I5=record b:byte;a:single; function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;
T6=record a:real;b:real; end;I6=record a:real;b:real; function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;
T7=record a:single;b:smallint; end;I7=record a:single;b:smallint; function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;
procedure Run0;
begin
 var a:T0;var b:=a;b.a:=-a.a;Write('0|',Object(a).Equals(b),'|',EqualityComparer&<T0>.Default.Equals(a,b));
 a.a:=Single.Parse('NaN');b:=a;b.a:=-a.a;Write('|',Object(a).Equals(b),'|',EqualityComparer&<T0>.Default.Equals(a,b));b:=a;Writeln('|',Object(a).Equals(b),'|',EqualityComparer&<T0>.Default.Equals(a,b));
 var c:I0;var d:=c;d.a:=-c.a;Write('inherited-0|',c.Equals(d));c.a:=Single.Parse('NaN');d:=c;d.a:=-c.a;Write('|',c.Equals(d));d:=c;Writeln('|',c.Equals(d));
end;
procedure Run1;
begin
 var a:T1;var b:=a;b.a:=-a.a;Write('1|',Object(a).Equals(b),'|',EqualityComparer&<T1>.Default.Equals(a,b));
 a.a:=Double.Parse('NaN');b:=a;b.a:=-a.a;Write('|',Object(a).Equals(b),'|',EqualityComparer&<T1>.Default.Equals(a,b));b:=a;Writeln('|',Object(a).Equals(b),'|',EqualityComparer&<T1>.Default.Equals(a,b));
 var c:I1;var d:=c;d.a:=-c.a;Write('inherited-1|',c.Equals(d));c.a:=Double.Parse('NaN');d:=c;d.a:=-c.a;Write('|',c.Equals(d));d:=c;Writeln('|',c.Equals(d));
end;
procedure Run2;
begin
 var a:T2;var b:=a;b.a:=-a.a;Write('2|',Object(a).Equals(b),'|',EqualityComparer&<T2>.Default.Equals(a,b));
 a.a:=Single.Parse('NaN');b:=a;b.a:=-a.a;Write('|',Object(a).Equals(b),'|',EqualityComparer&<T2>.Default.Equals(a,b));b:=a;Writeln('|',Object(a).Equals(b),'|',EqualityComparer&<T2>.Default.Equals(a,b));
 var c:I2;var d:=c;d.a:=-c.a;Write('inherited-2|',c.Equals(d));c.a:=Single.Parse('NaN');d:=c;d.a:=-c.a;Write('|',c.Equals(d));d:=c;Writeln('|',c.Equals(d));
end;
procedure Run3;
begin
 var a:T3;var b:=a;b.a:=-a.a;Write('3|',Object(a).Equals(b),'|',EqualityComparer&<T3>.Default.Equals(a,b));
 a.a:=Double.Parse('NaN');b:=a;b.a:=-a.a;Write('|',Object(a).Equals(b),'|',EqualityComparer&<T3>.Default.Equals(a,b));b:=a;Writeln('|',Object(a).Equals(b),'|',EqualityComparer&<T3>.Default.Equals(a,b));
 var c:I3;var d:=c;d.a:=-c.a;Write('inherited-3|',c.Equals(d));c.a:=Double.Parse('NaN');d:=c;d.a:=-c.a;Write('|',c.Equals(d));d:=c;Writeln('|',c.Equals(d));
end;
procedure Run4;
begin
 var a:T4;var b:=a;b.a:=-a.a;Write('4|',Object(a).Equals(b),'|',EqualityComparer&<T4>.Default.Equals(a,b));
 a.a:=Single.Parse('NaN');b:=a;b.a:=-a.a;Write('|',Object(a).Equals(b),'|',EqualityComparer&<T4>.Default.Equals(a,b));b:=a;Writeln('|',Object(a).Equals(b),'|',EqualityComparer&<T4>.Default.Equals(a,b));
 var c:I4;var d:=c;d.a:=-c.a;Write('inherited-4|',c.Equals(d));c.a:=Single.Parse('NaN');d:=c;d.a:=-c.a;Write('|',c.Equals(d));d:=c;Writeln('|',c.Equals(d));
end;
procedure Run5;
begin
 var a:T5;var b:=a;b.a:=-a.a;Write('5|',Object(a).Equals(b),'|',EqualityComparer&<T5>.Default.Equals(a,b));
 a.a:=Single.Parse('NaN');b:=a;b.a:=-a.a;Write('|',Object(a).Equals(b),'|',EqualityComparer&<T5>.Default.Equals(a,b));b:=a;Writeln('|',Object(a).Equals(b),'|',EqualityComparer&<T5>.Default.Equals(a,b));
 var c:I5;var d:=c;d.a:=-c.a;Write('inherited-5|',c.Equals(d));c.a:=Single.Parse('NaN');d:=c;d.a:=-c.a;Write('|',c.Equals(d));d:=c;Writeln('|',c.Equals(d));
end;
procedure Run6;
begin
 var a:T6;var b:=a;b.a:=-a.a;Write('6|',Object(a).Equals(b),'|',EqualityComparer&<T6>.Default.Equals(a,b));
 a.a:=Double.Parse('NaN');b:=a;b.a:=-a.a;Write('|',Object(a).Equals(b),'|',EqualityComparer&<T6>.Default.Equals(a,b));b:=a;Writeln('|',Object(a).Equals(b),'|',EqualityComparer&<T6>.Default.Equals(a,b));
 var c:I6;var d:=c;d.a:=-c.a;Write('inherited-6|',c.Equals(d));c.a:=Double.Parse('NaN');d:=c;d.a:=-c.a;Write('|',c.Equals(d));d:=c;Writeln('|',c.Equals(d));
end;
procedure Run7;
begin
 var a:T7;var b:=a;b.a:=-a.a;Write('7|',Object(a).Equals(b),'|',EqualityComparer&<T7>.Default.Equals(a,b));
 a.a:=Single.Parse('NaN');b:=a;b.a:=-a.a;Write('|',Object(a).Equals(b),'|',EqualityComparer&<T7>.Default.Equals(a,b));b:=a;Writeln('|',Object(a).Equals(b),'|',EqualityComparer&<T7>.Default.Equals(a,b));
 var c:I7;var d:=c;d.a:=-c.a;Write('inherited-7|',c.Equals(d));c.a:=Single.Parse('NaN');d:=c;d.a:=-c.a;Write('|',c.Equals(d));d:=c;Writeln('|',c.Equals(d));
end;
begin Run0;Run1;Run2;Run3;Run4;Run5;Run6;Run7;end.