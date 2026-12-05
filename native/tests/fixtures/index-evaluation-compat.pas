program IndexEvaluationReference;
uses System;
var receivers,arguments:integer;
var values:=Arr(3,1,1,4,4,2);
var items:=new List<integer>(values);
function ArraySource:array of integer;
begin Inc(receivers);Result:=values;end;
function ListSource:List<integer>;
begin Inc(receivers);Result:=items;end;
function StartIndex:integer;
begin Inc(arguments);Result:=3;end;
begin
  Writeln(ArraySource.LastIndexMin,'|',receivers,'|',arguments);
  Writeln(ListSource.LastIndexMax(StartIndex),'|',receivers,'|',arguments);
  Writeln(ListSource.IndexMin(StartIndex),'|',receivers,'|',arguments);
  Writeln(ArraySource.LastIndexMax(StartIndex),'|',receivers,'|',arguments);
end.