program AggregateEvaluationReference;
uses System;
var values:=Arr(1,2);var calls:integer;
type Item=class end;
function Source:array of integer;
begin Write('S');Result:=values;end;
function Seed:integer;
begin Write('I');values[0]:=7;Result:=10;end;
function FoldFactory:(integer,integer)->integer;
begin Write('F');values[1]:=8;Result:=(acc,x)->acc+x;end;
function ResultFactory:integer->string;
begin Write('R');Result:=acc->'total='+acc;end;
function Pick(a,b:Item):Item;
begin Inc(calls);Result:=a;end;
begin
  var resultValue:=Source.Aggregate(Seed,FoldFactory,ResultFactory);Writeln('|',resultValue);
  var entries:=new Item[1];Writeln(entries.Aggregate(Pick)=nil,'|',calls);
end.