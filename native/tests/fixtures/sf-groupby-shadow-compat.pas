uses SF,System.Linq;
type Holder=class
public function GrBy(value:integer):integer:=value+5;
end;
function GrBy(value:integer):integer:=value+7;
begin
  var instance:=new Holder;Writeln(instance.GrBy(1));Writeln(GrBy(2));
  Writeln(Arr(1,2,1).GrBy(value->value).Count);
end.