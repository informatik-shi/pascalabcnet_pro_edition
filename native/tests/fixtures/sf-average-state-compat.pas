program SFAverageStateReference;
uses SF;
var evaluations:integer;
function Values:array of integer;begin Inc(evaluations);Result:=Arr(1,2,6);end;
begin
  Writeln(Values.Av,'|',evaluations);
  var fixedValues:array[-1..0] of integer;fixedValues[-1]:=2;fixedValues[0]:=3;Writeln(fixedValues.Av);
  var lazy:=Range(1,5).Where(x->x mod 2=1);Writeln(lazy.Av);
  var resultValue:=Arr(1,2).Av;Writeln(resultValue.GetType.Name);
end.