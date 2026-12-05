uses LinearAlgebraML,System.Collections.Generic;
type Transform=real->real;Predicate=real->boolean;Indexed=(real,integer)->boolean;
Ints=array of integer;Query=sequence of integer;ApplyFunc=Transform->Vector;
begin
  var value:=new Vector(Arr(1,2,3));
  var apply:ApplyFunc:=value.Apply;var again:ApplyFunc:=value.Apply;
  var select:Ints->Vector:=value.SubvectorBy;
  var indices:Predicate->Query:=value.Indices;var indexedIndices:Indexed->Query:=value.Indices;
  Writeln(apply(x->x+1),'|',select(Arr(1,1)));
  Writeln(indices(x->x>1).ToArray,'|',indexedIndices((x,i)->i=0).ToArray);
  Writeln(apply=again,'|',EqualityComparer&<ApplyFunc>.Default.Equals(apply,again));
end.
