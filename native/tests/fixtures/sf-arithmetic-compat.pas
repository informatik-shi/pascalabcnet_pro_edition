program SFArithmeticReference;
uses SF,System.Collections.Generic;
type DivisorTest=integer->boolean;
     IntUpdate=procedure(var value:integer; other:integer);
begin
  var a:=12;var n:shortint:=9;var negative:=-12;var minimumValue:=(-MaxInt-1);
  Writeln(a.D(3),'|',a.ND(5),'|',negative.D(3),'|',a.D(6));

  var minimum:=10;var maximum:=-10;
  SF.ReMin(minimum,3);ReMin(minimum,5);ReMax(maximum,-3);SF.ReMax(maximum,-5);
  Writeln(minimum,'|',maximum);
  var saved:IntUpdate:=SF.ReMin;saved(minimum,-7);Writeln(minimum);
  var low:=1.5;var high:=1.5;
  ReMin(low,Double.NaN);ReMax(high,Double.NaN);Writeln(low,'|',high);
  ReMin(low,-2);ReMax(high,3);Writeln(low,'|',high);
  var nanLow:=Double.NaN;var nanHigh:=Double.NaN;
  ReMin(nanLow,1.0);ReMax(nanHigh,1.0);Writeln(Double.IsNaN(nanLow),'|',Double.IsNaN(nanHigh));
  Writeln('Z'-'A');
end.