program SFAggregateMutationReference;
uses SF,System;
var values:=new List<integer>(Arr(1,2));
function Combine(acc,x:integer):integer;
begin Write('C');values.Add(9);Result:=acc+x;end;
begin
  try var resultValue:=values.Agr(0,Combine);except on e:Exception do Writeln('mutation:',e.GetType.Name);end;
  try var resultValue:=Arr(1).Agr(7,nil);except on e:Exception do Writeln('literal:',e.GetType.Name);end;
end.