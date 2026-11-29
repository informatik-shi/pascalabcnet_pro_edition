program FloatingConstants;
uses System,System.Collections.Generic;
type SmallFloat=single; WideFloat=real;
const SingleNan=Single.NaN; DoubleNan=Double.NaN;
begin
  Writeln(Single.NaN.ToString('R'),'|',Single.PositiveInfinity.ToString('R'),'|',Single.NegativeInfinity.ToString('R'));
  Writeln(Double.NaN.ToString('R'),'|',Double.PositiveInfinity.ToString('R'),'|',Double.NegativeInfinity.ToString('R'));
  Writeln(Single.MaxValue.ToString('R'),'|',Single.MinValue.ToString('R'),'|',Single.Epsilon.ToString('R'));
  Writeln(Double.MaxValue.ToString('R'),'|',Double.MinValue.ToString('R'),'|',Double.Epsilon.ToString('R'));
  Writeln(EqualityComparer&<single>.Default.GetHashCode(Single.NaN),'|',EqualityComparer&<real>.Default.GetHashCode(Double.NaN));
  Writeln(System.Single.PositiveInfinity=Single.PositiveInfinity,'|',System.Double.NegativeInfinity=Double.NegativeInfinity);
  Writeln(real.MaxValue=Double.MaxValue,'|',real.Epsilon=Double.Epsilon);
  Writeln(SmallFloat.Epsilon=single.Epsilon,'|',WideFloat.MaxValue=Double.MaxValue);
  Writeln(EqualityComparer&<single>.Default.Equals(SingleNan,Single.NaN),'|',EqualityComparer&<real>.Default.Equals(DoubleNan,real.NaN));
  var values:=Arr(real.NegativeInfinity,real.NaN,real.PositiveInfinity,real(0));
  Sort(values); Writeln(values.Select(v->v.ToString('R')).JoinToString('|'));
  var format:()->string:=System.Double.NegativeInfinity.ToString;
  Writeln(format());
end.