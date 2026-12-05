uses System.Linq;
type Enumerable=class
public static function GroupBy(value:integer):integer:=value+10;
end;
begin
  Writeln(Enumerable.GroupBy(1));
  Writeln(System.Linq.Enumerable.GroupBy(Arr(1,2,1),x->x).Count);
end.
