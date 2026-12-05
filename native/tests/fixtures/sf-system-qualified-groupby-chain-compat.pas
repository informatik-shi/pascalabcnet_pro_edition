uses System,System.Linq;
begin
  Writeln(System.Linq.Enumerable.GroupBy(Arr(1,2,1),x->x).Count);
  Writeln(System.Linq.Enumerable.GroupBy(Arr(1,2,1),x->x).GetType.Name);
end.
