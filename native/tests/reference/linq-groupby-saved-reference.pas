uses System.Linq;
type Selector=integer->integer;Groups=sequence of IGrouping<integer,integer>;
begin
  var data:=Arr(1,2,1);
  var callback:Selector->Groups:=data.GroupBy;
  Writeln(callback(x->x).Count);
end.
