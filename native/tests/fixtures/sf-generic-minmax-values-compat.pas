program GenericMinMaxValuesReference;
uses System;
type Choice=(First,Second);
begin
  Writeln(Min&<integer>(3,1,2),'|',Max&<integer>(3,1,2,4,5));
  var values:=Arr(3,1,2);Writeln(PABCSystem.Min&<integer>(values),'|',PABCSystem.Max&<integer>(values));
  Writeln(Min&<real>(1,2.5),'|',Max&<int64>(1,3,2));
  Writeln(Min&<boolean>(True,False),'|',Max&<char>('a','c','b'));
  var n:=Double.NaN;Writeln(Min&<real>(1.0,n,2.0),'|',Max&<real>(1.0,n,2.0));
  Writeln(Min&<single>(single(1),single(n)),'|',Max&<single>(single(1),single(n)));
  Writeln(Min&<string>('bb',nil,'aa'),'|',Max&<string>('bb',nil,'aa'));Writeln(Min&<string>(nil,nil)=nil,'|',Max&<string>(nil)=nil);
  Writeln(Min&<BigInteger>(BigInteger(3),BigInteger(1)),'|',Max&<BigInteger>(BigInteger(3),BigInteger(1)));
  Writeln(Min&<Object>(Object(3),Object(1)),'|',Max&<Choice>(Choice.First,Choice.Second));
end.