uses SF,System.Linq;
type Holder=class
public function GroupBy(value:integer):integer:=value+5;
end;
function GroupBy(value:integer):integer:=value+7;
begin
  var instance:=new Holder;Writeln(instance.GroupBy(1));Writeln(GroupBy(2));
  Writeln(Arr(1,2,1).GroupBy(value->value).Count);
end.