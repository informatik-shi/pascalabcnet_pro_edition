uses System.Collections.Generic;
function Factory:integer->integer;begin Write('F');Result:=x->x;end;
begin
  var selector:integer->integer:=x->x;
  try System.Linq.Enumerable.GroupBy&<integer,integer>(nil,selector);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try System.Linq.Enumerable.GroupBy(nil,selector);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try System.Linq.Enumerable.GroupBy&<integer,integer>(nil,selector,nil);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try System.Linq.Enumerable.GroupBy(nil,Factory());except on e:System.Exception do Writeln(e.GetType.Name);end;
end.
