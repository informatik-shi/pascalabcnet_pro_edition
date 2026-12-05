program SFAggregateNumericReference;
uses SF,System;
function Wide(acc:int64;x:integer):int64:=acc+x;
function Big(acc:BigInteger;x:integer):BigInteger:=acc+x;
function Fraction(acc:real;x:integer):real:=acc+x/2;
begin
  var a:=Arr(1,2,3);var wideValue:=a.Agr(int64(0),Wide);Writeln(wideValue.GetType.Name,'|',wideValue);
  var bigValue:=a.Agr(BigInteger(0),Big);Writeln(bigValue.GetType.Name,'|',bigValue);
  var realValue:=a.Agr(0.0,Fraction);Writeln(realValue.GetType.Name,'|',realValue);
  var empty:=new integer[0];var text:(string,integer)->string:=(acc,x)->acc+x;Writeln(empty.Agr(nil,text)=nil);
end.