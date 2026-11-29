program ScalarCompareOverloads;
uses System;
type Kind=(First,Second);
begin
 var number:=1;var boxed:Object:=number;var wide:int64:=4294967297;
 Writeln(number.CompareTo(boxed),'|',number.CompareTo(nil),'|',number.CompareTo(wide));
 var compare:Object->integer:=number.CompareTo;number:=2;Writeln(compare(1),'|',compare(nil));
 var small:=Single.NaN;Writeln(small.CompareTo(Double.NaN),'|',Single.PositiveInfinity.CompareTo(Double.MaxValue));
 var text:string:='a';var sameText:string:='a';var character:char:='a';Writeln(text.CompareTo(character),'|',text.CompareTo(nil));
 var textCompare:Object->integer:=text.CompareTo;Writeln(textCompare(sameText),'|',textCompare(nil));
 var enumValue:=Kind.Second;var enumCompare:Object->integer:=enumValue.CompareTo;
 Writeln(enumCompare(Kind.First),'|',enumCompare(nil));
 var big:=BigInteger.Parse('123456789012345678901234567890');var signed:int64->integer:=big.CompareTo;var unsigned:uint64->integer:=big.CompareTo;
 var objectCompare:Object->integer:=big.CompareTo;Writeln(signed(0),'|',unsigned(0),'|',objectCompare(nil));
end.