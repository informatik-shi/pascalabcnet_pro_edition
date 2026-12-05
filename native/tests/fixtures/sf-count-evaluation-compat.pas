program SFCountEvaluationReference;
uses SF,System;
var receivers,arguments:integer;
var values:=Arr(1,2,2,3);
function Source:array of integer;
begin Inc(receivers);Result:=values;end;
function Predicate:integer->boolean;
begin Inc(arguments);Result:=x->x>1;end;
function Value:integer;
begin Inc(arguments);Result:=2;end;
begin
  Writeln(Source.Cnt(Predicate),'|',receivers,'|',arguments);
  Writeln(Source.Cnt(Value),'|',receivers,'|',arguments);
  Writeln(Source.CountOf(Value),'|',receivers,'|',arguments);
end.