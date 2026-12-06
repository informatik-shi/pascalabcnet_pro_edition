uses GraphWPF,LinearAlgebraML;
type Planar=GraphWPF.Vector;Dot=GraphWPF.Point;
begin
  var planarEqual:(Planar,Planar)->boolean:=Planar.Equals;
  var pointEqual:(Dot,Dot)->boolean:=Dot.Equals;
  var v:=GraphWPF.Vect(1,2);var p:=GraphWPF.Pnt(1,2);
  Writeln(planarEqual(v,v),'|',pointEqual(p,p));
  var Vector:=17;
  Writeln(Vector,'|',GraphWPF.Vector.Equals(v,v),'|',GraphWPF.Point.Equals(p,p));
Window.Close;
end.
