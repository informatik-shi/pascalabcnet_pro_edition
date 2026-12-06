uses GraphWPF;
type Holder=class
public
  p:Point:=Pnt(1.25,2.5);
  v:Vector:=Vect(3.5,4.25);
end;
type Pair=record p:Point;v:Vector;end;
begin
  var h:=new Holder;var r:Pair;r.p:=h.p;r.v:=h.v;
  Writeln(h,'|',r);
  SetDecimalSeparator(',');Writeln(h,'|',r);SetDecimalSeparator('.');
Window.Close;
end.
