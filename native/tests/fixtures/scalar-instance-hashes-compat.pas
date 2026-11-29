program ScalarInstanceHashes;
uses System;
type Kind=(First,Second);
begin
 foreach var value in Arr(-1,0,1,MaxInt) do Writeln(value.GetHashCode());
 var text:='hello';var hashText:()->integer:=text.GetHashCode; text:='changed';Writeln(hashText());
 var small:single:=Single.NaN;var wide:real:=Double.NaN;
 Writeln(small.GetHashCode(),'|',wide.GetHashCode());
 Writeln(True.GetHashCode(),'|',False.GetHashCode(),'|',#65.GetHashCode());
 var enumValue:=Kind.Second;var hashEnum:()->integer:=enumValue.GetHashCode;enumValue:=Kind.First;Writeln(hashEnum(),'|',enumValue.GetHashCode());
 var big:=BigInteger.Parse('123456789012345678901234567890');Writeln(big.GetHashCode());
 foreach var value in Arr&<string>('',#0,'a'+#0+'b','Москва','😀') do Writeln(value.GetHashCode());
 var tiny:shortint:=-1;var shortValue:smallint:=1;var octet:byte:=255;var code:word:=65535;var wideValue:int64:=4294967296;
 Writeln(tiny.GetHashCode(),'|',shortValue.GetHashCode(),'|',octet.GetHashCode(),'|',code.GetHashCode(),'|',wideValue.GetHashCode());
end.