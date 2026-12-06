uses GraphWPF;
type VectorsFn=(Vector,Vector)->real;
var calls:=0;
function Argument:VectorsFn;
begin Inc(calls);Write('R');Result:=Vector.CrossProduct;end;
begin
  var missing:VectorsFn;
  try missing.Equals(Argument());except on e:Exception do Writeln('|',calls,'|',e.GetType.Name);end;
  Window.Close;
end.
