program ScalarEquals;
uses System;
type Kind=(First,Second);
begin
 var number:=1;var wide:int64:=1;var small:single:=1;var realValue:real:=1;var shortValue:smallint:=1;
 Writeln(number.Equals(byte(1)),'|',number.Equals(wide),'|',number.Equals(realValue),'|',number.Equals(nil));
 Writeln(shortValue.Equals(1),'|',shortValue.Equals(number),'|',wide.Equals(number));
 Writeln(small.Equals(1.0),'|',small.Equals(realValue),'|',realValue.Equals(small));
 var nan:=Double.NaN;Writeln(nan.Equals(Double.NaN),'|',nan=Double.NaN);
 var text:string:='a';var letter:char:='a';Writeln(text.Equals(letter),'|',letter.Equals(integer(97)));
 var boxed:Object:=number;Writeln(number.Equals(boxed),'|',wide.Equals(boxed));
 var enumValue:=Kind.Second;Writeln(enumValue.Equals(Kind.Second),'|',enumValue.Equals(1));
 var typed:integer->boolean:=number.Equals;var untyped:Object->boolean:=number.Equals;
 number:=2;Writeln(typed(1),'|',untyped(1),'|',untyped(wide));
 var largeWide:int64:=4294967297;var largeInt:=65537;var negativeInt:integer:=-1;var octet:byte:=255;
 Writeln(integer(1).Equals(largeWide),'|',shortValue.Equals(largeInt),'|',octet.Equals(negativeInt));
 Writeln(shortValue.Equals(65537),'|',octet.Equals(-1));
 var infinity:=Single.PositiveInfinity;var missingSingle:=Single.NaN;
 Writeln(infinity.Equals(Double.MaxValue),'|',missingSingle.Equals(Double.NaN),'|',Double.NaN.Equals(Single.NaN));
 var big:=BigInteger(65);Writeln(big.Equals(#65),'|',big.Equals(integer(65)),'|',True.Equals(byte(1)));
 var sameText:string->boolean:=text.Equals;var objectText:Object->boolean:=text.Equals;
 Writeln(sameText('a'),'|',objectText(letter),'|',sameText(nil));
end.