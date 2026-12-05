program SFJoinStateReference;
uses SF;
var evaluations:integer;
function Values:array of integer;begin Inc(evaluations);Result:=Arr(1,2);end;
function Separator:string;begin Inc(evaluations);Result:=':';end;
begin
  Writeln(Values.JtS(Separator),'|',evaluations);
  var boxedValues:=new Object[3];boxedValues[0]:=42;boxedValues[1]:=nil;boxedValues[2]:=Arr(1,2);Writeln(boxedValues.JtS('|'));
  var words:=Arr('aa',nil,'bb');Writeln(words.Concat,'|',words.JtS('/'));
  var shortValue:string[5]:='abc';Writeln(shortValue.ToS,'|',shortValue.JtS('-'));
  var realValues:=Arr(1.25,2.5);Writeln(realValues.Str);
end.