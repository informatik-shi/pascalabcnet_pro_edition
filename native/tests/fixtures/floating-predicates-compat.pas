program FloatingPredicates;
uses System;
type SmallFloat=single;WideFloat=real;
begin
  foreach var value in Arr(single(0),single.Parse('-0'),Single.Epsilon,Single.MaxValue,Single.MinValue,Single.NaN,Single.PositiveInfinity,Single.NegativeInfinity) do
    Writeln(Single.IsNaN(value),'|',Single.IsInfinity(value),'|',Single.IsPositiveInfinity(value),'|',Single.IsNegativeInfinity(value));
  foreach var value in Arr(real(0),StrToReal('-0'),Double.Epsilon,Double.MaxValue,Double.MinValue,Double.NaN,Double.PositiveInfinity,Double.NegativeInfinity) do
    Writeln(Double.IsNaN(value),'|',Double.IsInfinity(value),'|',Double.IsPositiveInfinity(value),'|',Double.IsNegativeInfinity(value));
  var smallTest:single->boolean:=System.Single.IsNaN;
  var wideTest:real->boolean:=System.Double.IsInfinity;
  Writeln(smallTest(Single.NaN),'|',wideTest(Double.NegativeInfinity));
  var positive:real->boolean:=WideFloat.IsPositiveInfinity;
  var negative:single->boolean:=SmallFloat.IsNegativeInfinity;
  Writeln(positive(Double.PositiveInfinity),'|',negative(Single.NegativeInfinity));
  Writeln(real.IsNaN(Double.NaN),'|',Single.IsInfinity(1),'|',Double.IsInfinity(single(1)));
  var calls:=0;
  var next:=function:real->begin calls+=1;Result:=Double.NaN;end;
  Writeln(Double.IsNaN(next()),'|',calls);
  Writeln(Arr(Double.NaN,Double.PositiveInfinity,real(1)).Select(Double.IsNaN).JoinToString('|'));
end.