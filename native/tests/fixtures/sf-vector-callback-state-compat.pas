uses LinearAlgebraML;
begin
  var value:=new Vector(Arr(1,2,3));var seen:=0;
  var resultValue:=value.Apply(x->begin Inc(seen);if seen=1 then value[1]:=9;Result:=x+1;end);
  Writeln(seen,'|',value,'|',resultValue);
  var calls:=0;var query:=value.Indices(x->begin Inc(calls);Result:=x>2;end);
  Writeln(calls);value[0]:=7;Writeln(query.ToArray,'|',calls);Writeln(query.ToArray,'|',calls);
end.
