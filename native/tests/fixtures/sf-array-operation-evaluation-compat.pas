program SFArrayEvaluationReference;
uses SF;
var receivers,arguments:integer;
var values:=Arr(1,2,3);
function Source:array of integer;
begin Inc(receivers);Result:=values;end;
function Mapper:integer->integer;
begin Inc(arguments);Result:=x->x+1;end;
begin
  var copied:=Source.Tr(Mapper);Writeln(copied.JtS(','),'|',receivers,'|',arguments);
  SF.Tr(Source,Mapper);Writeln(values.JtS(','),'|',receivers,'|',arguments);
  var q:=Source.Rev;Writeln(receivers);SF.Rev(Source);Writeln(values.JtS(','),'|',q.JtS(','),'|',receivers);
end.