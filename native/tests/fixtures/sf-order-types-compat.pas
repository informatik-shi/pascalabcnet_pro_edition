uses SF,System;
type Choice=(Alpha,Beta,Gamma);
Own=class public function Ord:integer:=42;function Order:integer:=7;end;
begin
  var flags:=Arr(True,False,True);Writeln(flags.Ord.ToArray);
  var choices:=Arr(Gamma,Alpha,Beta);Writeln(choices.Ord.ToArray);
  var amounts:=Arr(BigInteger(3),BigInteger(-1),BigInteger(2));Writeln(amounts.Ord.ToArray);
  var dates:=Arr(new DateTime(2020,1,3),new DateTime(2020,1,1));var days:=dates.Ord.ToArray;Writeln(days[0].Day,'|',days[1].Day);
  var nan:=Double.NaN;var reals:=Arr(1.0,nan,-2.0);Writeln(reals.Ord.ToArray,'|',reals.OrdD.ToArray);
  var singles:=Arr(single(1),single(nan),single(-2));Writeln(singles.Ord.ToArray);
  var missing:string:=nil;var words:=Arr('bb',missing,'aa',missing);var text:=words.Order.ToArray;Writeln(text[0]=nil,'|',text[1]=nil,'|',text[2],'|',text[3]);
  var objects:=Arr(Object('bb'),Object('AA'),Object('aa'),Object('BB'));var sortedObjects:=objects.Order.ToArray;foreach var entry in sortedObjects do Write(entry,'/');Writeln;
  var instance:=new Own;Writeln(instance.Ord,'|',instance.Order);
  var numbers:=Arr(3,1,2);Writeln(numbers.Ord&<integer>().ToArray,'|',numbers.OrdD&<integer>().ToArray);
end.