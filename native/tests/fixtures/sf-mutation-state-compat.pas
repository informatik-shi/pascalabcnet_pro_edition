program SFMutationStateReference;
uses SF,System.Collections.Generic;
type IntUpdate=procedure(var value:integer; other:integer);
     RealUpdate=procedure(var value:real; other:real);
     Holder=record Value:integer;end;
var evaluations:integer;
function Candidate:integer;begin Inc(evaluations);Result:=-4;end;
begin
  var values:=Arr(8,3);var state:Holder;state.Value:=9;
  SF.ReMin(values[0],Candidate);ReMax(state.Value,12);
  Writeln(values,'|',state.Value,'|',evaluations);
  var first:IntUpdate:=SF.ReMin;var second:IntUpdate:=ReMin;var maximum:IntUpdate:=SF.ReMax;
  var equals:=EqualityComparer&<IntUpdate>.Default;
  Writeln(equals.Equals(first,second),'|',equals.Equals(first,maximum));
  first(state.Value,-7);maximum(values[1],values[1]);Writeln(state.Value,'|',values);
  var f:RealUpdate:=SF.ReMin;var g:RealUpdate:=SF.ReMax;
  var low:=4.5;var high:=4.5;f(low,1);g(high,8);Writeln(low,'|',high);
  var count:=0;var divisor:=3;
  Writeln(divisor.D(1),'|',divisor.ND(2));
  Writeln('А'-'A','|','a'-'z','|',#0-#65535);
end.