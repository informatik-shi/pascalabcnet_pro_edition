uses GraphWPF;
type Pair=GraphWPF.Vector;
begin
  var a:=Vect(1,2);
  var equalVector:Vector->boolean:=a.Equals;
  var equalObject:object->boolean:=a.Equals;
  var hash:()->integer:=a.GetHashCode;
  var equalStatic:(Pair,Pair)->boolean:=Pair.Equals;
  a.X:=9;
  Writeln(equalVector(Vect(1,2)),'|',equalObject(object(Vect(1,2))),'|',equalStatic(Vect(real.NaN,2),Vect(real.NaN,2)));
  Writeln(hash()=Vect(1,2).GetHashCode);
  var p:=Pnt(3,4);var pointEqual:Point->boolean:=p.Equals;
  p.Y:=8;Writeln(pointEqual(Pnt(3,4)),'|',pointEqual(Pnt(3,8)));
  var inheritedEqual:(object,object)->boolean:=GraphWPF.Vector.Equals;
  var fromObject:(object,object)->boolean:=object.Equals;
  Writeln(inheritedEqual(1,1),'|',inheritedEqual.Equals(fromObject));
  var inferred:=a.Equals;var staticInferred:=Point.Equals;
  Writeln(inferred(Vect(9,2)),'|',staticInferred(Pnt(3,4),Pnt(3,4)));
Window.Close;
end.
