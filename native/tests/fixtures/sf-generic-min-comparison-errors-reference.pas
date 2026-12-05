program GenericMinComparisonErrorsReference;
uses System;
type Plain=record value:integer;end;Values=set of integer;
begin
  var a,b:Plain;
  try var result:=Min&<Plain>(a,b);except on e:Exception do Writeln('record:',e.GetType.Name);end;
  var first:Values:=[1];var second:Values:=[2];
  try var result:=Min&<Values>(first,second);except on e:Exception do Writeln('set:',e.GetType.Name);end;
end.