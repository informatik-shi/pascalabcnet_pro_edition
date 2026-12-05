program SFStringEvaluationReference;
uses SF;
var evaluations:integer;
function TextValue:string;begin Inc(evaluations);Result:='42';end;
function ArrayValue:array of integer;begin Inc(evaluations);Result:=Arr(1,2);end;
type Sample=class public function ToI:integer:=77;property Len:integer read 8;end;
begin
  Writeln(TextValue.ToI,'|',evaluations);
  Writeln(ArrayValue.Len,'|',evaluations);
  var text:='Я😀';Writeln(text.Len);
  var value:=new Sample;Writeln(value.ToI,'|',value.Len);
  var numeric:='1234.5';Writeln(numeric.ToR);
  var signs:='+12 -4 0';Writeln(signs.ToIs);
end.