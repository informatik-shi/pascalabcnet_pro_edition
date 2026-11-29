uses System;type R=record n:integer;function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;Shade=(Red,Blue);AllOrdinals=record s8:shortint;u8:byte;s16:smallint;u16:word;s32:integer;u32:longword;s64:int64;u64:uint64;c:char;b:boolean;e:Shade;function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;end;begin var a:R;var b:=a;Writeln(a.Equals(b));b.n:=1;Writeln(a.Equals(b),'|',a.Equals(nil),'|',a.Equals(1));
var x:AllOrdinals;var y:=x;Writeln(x.Equals(y));
y:=x;y.s8:=1;Writeln(x.Equals(y));
y:=x;y.u8:=1;Writeln(x.Equals(y));
y:=x;y.s16:=1;Writeln(x.Equals(y));
y:=x;y.u16:=1;Writeln(x.Equals(y));
y:=x;y.s32:=1;Writeln(x.Equals(y));
y:=x;y.u32:=1;Writeln(x.Equals(y));
y:=x;y.s64:=1;Writeln(x.Equals(y));
y:=x;y.u64:=1;Writeln(x.Equals(y));
y:=x;y.c:='a';Writeln(x.Equals(y));
y:=x;y.b:=True;Writeln(x.Equals(y));
y:=x;y.e:=Blue;Writeln(x.Equals(y));end.