uses GraphWPF;
procedure Check(const v:Vector;const p:Point);
begin
  Writeln(v.Equals(Vect(1,2)),'|',p.Equals(Pnt(3,4)),'|',v.GetHashCode=Vect(1,2).GetHashCode);
  var snapshot:Vector->boolean:=v.Equals;
  v.Negate();Writeln(snapshot(Vect(1,2)),'|',v.Equals(Vect(-1,-2)));
end;
begin
  var v:=Vect(1,2);Check(v,Pnt(3,4));Writeln(v.X,'|',v.Y);
Window.Close;
end.
