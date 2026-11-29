program BigEqualsMethods;
uses System;
begin
 var value:=BigInteger(65);
 var signedTest:int64->boolean:=value.Equals;
 var unsignedTest:uint64->boolean:=value.Equals;
 value:=0;Writeln(signedTest(65),'|',unsignedTest(65),'|',signedTest(-1));
 var enormous:=BigInteger.Parse('123456789012345678901234567890');
 var signedHuge:int64->boolean:=enormous.Equals;var unsignedHuge:uint64->boolean:=enormous.Equals;
 Writeln(signedHuge(0),'|',unsignedHuge(0));
 var maximum:uint64:=18446744073709551615;
 var full:=BigInteger(maximum);var fullTest:uint64->boolean:=full.Equals;
 Writeln(fullTest(maximum),'|',fullTest(0));
end.