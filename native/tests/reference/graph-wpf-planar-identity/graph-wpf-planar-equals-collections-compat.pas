uses GraphWPF;
type Holder=record v:Vector;end;
begin
  var vectors:=new List<Vector>;vectors.Add(Vect(real.NaN,2));
  Writeln(vectors.Contains(Vect(real.NaN,2)),'|',vectors.Contains(Vect(2,real.NaN)));
  var points:=new HashSet<Point>;points.Add(Pnt(real.NaN,2));points.Add(Pnt(real.NaN,2));
  Writeln(points.Count,'|',points.Contains(Pnt(real.NaN,2)));
  var zero:=new Dictionary<Vector,integer>;
  zero.Add(Vect(0.0,-0.0),7);Writeln(zero[Vect(-0.0,0.0)]);
  var boxed:object:=Vect(real.NaN,2);var other:object:=Vect(real.NaN,2);
  Writeln(boxed.Equals(other),'|',boxed.Equals(object(Pnt(real.NaN,2))),'|',boxed.GetHashCode=other.GetHashCode);
  var a,b:Holder;a.v:=Vect(real.NaN,2);b.v:=Vect(real.NaN,2);
  Writeln(object(a).Equals(object(b)));
Window.Close;
end.
