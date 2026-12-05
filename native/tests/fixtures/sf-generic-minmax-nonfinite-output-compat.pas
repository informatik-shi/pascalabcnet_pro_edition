program NonfiniteOutputReference;
uses System;
begin
  var nan:=Double.NaN;var positive:=Double.PositiveInfinity;var negative:=Double.NegativeInfinity;
  Writeln(nan,'|',single(nan),'|',positive,'|',negative);
  Writeln(FloatToStr(nan),'|',FloatToStr(positive),'|',FloatToStr(negative));
  Writeln(nan:8:2,'|',positive:10:2,'|',negative:10:2);
  var provider:=new NumberFormatInfo;provider.NaNSymbol:='not-number';provider.PositiveInfinitySymbol:='plus-inf';provider.NegativeInfinitySymbol:='minus-inf';
  Writeln(FloatToStr(nan,provider),'|',FloatToStr(positive,provider),'|',FloatToStr(negative,provider));
end.