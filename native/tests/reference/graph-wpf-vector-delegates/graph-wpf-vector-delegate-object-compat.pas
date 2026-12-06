uses GraphWPF;
type VectorsFn=(Vector,Vector)->real;
begin
  var a:VectorsFn:=Vector.CrossProduct;var b:VectorsFn:=Vector.CrossProduct;
  Writeln(a.Equals(b),'|',a.Equals(nil),'|',a.Equals(17),'|',a.GetHashCode()=b.GetHashCode());
  var boxed:object:=a;Writeln(a.Equals(boxed),'|',boxed.Equals(a));
  var extracted:=VectorsFn(boxed);Writeln(extracted(Vect(1,0),Vect(0,1)));
Window.Close;
end.
