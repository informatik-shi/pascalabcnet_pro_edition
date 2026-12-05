uses System.Linq;
type GroupHolder=class
public function GroupBy(value:integer):integer:=value+20;
end;
LinqHolder=class public Enumerable:GroupHolder;end;
RootHolder=class public Linq:LinqHolder;end;
begin
  var Enumerable:=new GroupHolder;Writeln(Enumerable.GroupBy(1));
  var System:=new RootHolder;System.Linq:=new LinqHolder;System.Linq.Enumerable:=new GroupHolder;
  Writeln(System.Linq.Enumerable.GroupBy(2));
end.
