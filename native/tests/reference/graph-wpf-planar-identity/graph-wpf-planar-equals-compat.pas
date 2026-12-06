uses GraphWPF;
begin
  var a:=Vect(1,2);var b:=Vect(1,2);var n:=Vect(real.NaN,2);
  Writeln(a.Equals(b),'|',a.Equals(Vect(2,1)),'|',n.Equals(n),'|',n=n);
  Writeln(Vector.Equals(a,b),'|',Vector.Equals(n,n));
  Writeln(a.Equals(object(b)),'|',a.Equals(object(Pnt(1,2))),'|',a.Equals(nil),'|',a.Equals(1));
  var p:=Pnt(real.NaN,2);
  Writeln(p.Equals(p),'|',Point.Equals(p,p),'|',p=p);
  Writeln(Vect(0.0,-0.0).Equals(Vect(-0.0,0.0)),'|',Pnt(0.0,-0.0).Equals(Pnt(-0.0,0.0)));
  Writeln(Vect(1,2).GetHashCode,'|',Pnt(1,2).GetHashCode,'|',Vect(0.0,-0.0).GetHashCode);
  Writeln(Vect(real.NaN,2).GetHashCode,'|',Vect(real.PositiveInfinity,real.NegativeInfinity).GetHashCode);
  Writeln(Vector.Equals(1,1),'|',Point.Equals(Vect(1,2),Vect(1,2)),'|',Vector.Equals(nil,nil));
Window.Close;
end.
