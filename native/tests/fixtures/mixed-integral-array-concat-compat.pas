program MixedIntegralArrayConcat;
function IntegerPart:array of integer;begin Write('I');Result:=Arr(7,8);end;
function BytePart:array of byte;begin Write('B');Result:=Arr(byte(1),byte(2));end;
begin
 var a:=Arr(7,8);
 var b_byte:=Arr(byte(1),byte(2));
 Writeln(b_byte+a,'|',a+b_byte,'|',TypeName(b_byte+a));
 var b_shortint:=Arr(shortint(1),shortint(2));
 Writeln(b_shortint+a,'|',a+b_shortint,'|',TypeName(b_shortint+a));
 var b_smallint:=Arr(smallint(1),smallint(2));
 Writeln(b_smallint+a,'|',a+b_smallint,'|',TypeName(b_smallint+a));
 var b_word:=Arr(word(1),word(2));
 Writeln(b_word+a,'|',a+b_word,'|',TypeName(b_word+a));
 var b_longword:=Arr(longword(1),longword(2));
 Writeln(b_longword+a,'|',a+b_longword,'|',TypeName(b_longword+a));
 var b_int64:=Arr(int64(1),int64(2));
 Writeln(b_int64+a,'|',a+b_int64,'|',TypeName(b_int64+a));
 var b_uint64:=Arr(uint64(1),uint64(2));
 Writeln(b_uint64+a,'|',a+b_uint64,'|',TypeName(b_uint64+a));
 Writeln(IntegerPart()+BytePart());Writeln(BytePart()+IntegerPart());
 var snapshot:=a+b_byte;a[0]:=99;b_byte[0]:=9;Writeln(snapshot);
 Writeln(Arr(longword.MaxValue)+Arr(integer.MinValue));
 Writeln(Arr(uint64.MaxValue)+Arr(0));
end.
