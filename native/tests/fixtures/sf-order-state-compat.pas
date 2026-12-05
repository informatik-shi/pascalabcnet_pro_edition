uses SF;
var factories:integer;
function Source:array of integer;begin Inc(factories);Write('S');Result:=Arr(3,1,2);end;
begin
  var calls:=0;var values:=Arr(3,1,2);var query:=values.Select(x->begin Inc(calls);Write(x,'/');Result:=x;end).Ord;
  Writeln('created|',calls);Writeln(query.Take(0).Count,'|',calls);
  values[0]:=0;var first:=query.First;Writeln('|',first,'|',calls);
  var all:=query.ToArray;Writeln('|',all,'|',calls);
  var saved:=Source.Ord;Writeln('|',factories);Writeln(saved.ToArray,'|',factories);
  var items:=new List<integer>;items.AddRange(Arr(3,1));var ordered:=items.Ord;items.Add(2);Writeln(ordered.ToArray);
end.