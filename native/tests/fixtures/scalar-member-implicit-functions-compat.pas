program ScalarImplicitFunctions;
uses System;
var calls:integer;
function WideValue:int64;begin calls+=1;Result:=4294967297;end;
begin
 var callback:()->int64:=WideValue;var number:=1;
 Writeln(number.Equals(callback),'|',calls);
 Writeln(number.CompareTo(callback),'|',calls);
end.