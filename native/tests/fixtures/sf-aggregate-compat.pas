program SFAggregateReference;
uses SF;
var calls:integer;
function Sum(acc,x:integer):integer;
begin Inc(calls);Result:=acc+x;end;
function Text(acc:string;x:integer):string:=acc+x;
begin
  var a:=Arr(1,2,3);Writeln(a.Agr(10,Sum),'|',calls);
  Writeln(a.Agr('',Text));
  var empty:=new integer[0];Writeln(empty.Agr(7,Sum),'|',calls);
  Writeln(a.Aggregate(1,(acc,x)->acc*x));
  var nilText:string:=nil;Writeln(a.Agr(nilText,Text));
  var fixedValues:array[2..4] of integer;fixedValues[2]:=1;fixedValues[3]:=2;fixedValues[4]:=3;Writeln(fixedValues.Agr(0,Sum));
end.