uses LinearAlgebraML;
begin
  var value:=new Vector(Arr(1,2,3));
  Writeln(value.Apply(x->x*2),'|',value.SubvectorBy(Arr(2,0,2)));
  Writeln(value.Indices(x->x>1).ToArray);
  Writeln(value.Indices((x,i)->x+i>3).ToArray);
  var empty:=new Vector(0);Writeln(empty.Apply(nil),'|',empty.SubvectorBy(new integer[0]));
end.
