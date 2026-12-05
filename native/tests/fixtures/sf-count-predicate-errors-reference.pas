program SFCountPredicateErrorsReference;
uses SF,System;
var sourceCalls,predicateCalls:integer;
function Source:array of integer;
begin Inc(sourceCalls);Result:=nil;end;
function Predicate:integer->boolean;
begin Inc(predicateCalls);Result:=nil;end;
begin
  var empty:=new integer[0];var a:=Arr(1,2);var p:integer->boolean;
  try Writeln(empty.Cnt(p));except on e:Exception do Writeln('emptyPredicate:',e.GetType.Name);end;
  try Writeln(a.Cnt(p));except on e:Exception do Writeln('predicate:',e.GetType.Name);end;
  try Writeln(Source.Cnt(Predicate));except on e:Exception do Writeln('source:',e.GetType.Name,'|',sourceCalls,'|',predicateCalls);end;
  try Writeln(a.Cnt(nil));except on e:Exception do Writeln('literal:',e.GetType.Name);end;
end.