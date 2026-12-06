uses System.Collections.Generic,GraphWPF;
type VectorsFn=(Vector,Vector)->real;
     FactoryFn=(real,real)->Vector;
begin
  var first:VectorsFn:=Vector.CrossProduct;
  var second:VectorsFn:=Vector.CrossProduct;var alias:=first;
  Writeln(first=second,'|',first.Equals(second),'|',first=alias,'|',first.Equals(alias));
  var values:=new List<VectorsFn>;values.Add(first);Writeln(values.Contains(second));
  var a:FactoryFn:=Vect;var b:FactoryFn:=GraphWPF.Vect;
  Writeln(a=b,'|',a.Equals(b));
Window.Close;
end.
