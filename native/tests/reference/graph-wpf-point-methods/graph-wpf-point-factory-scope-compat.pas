uses GraphWPF;
type Dot=GraphWPF.Point;
type Holder=class
  factory:(real,real)->Point:=Pnt;
end;
function Pnt(x,y:integer):integer:=7;
begin
  var h:=new Holder;var p:=h.factory(1,2);Writeln(p.X,'|',p.Y);
  var factory:(real,real)->Point:=Pnt;var user:(integer,integer)->integer:=Pnt;
  p:=factory(3,4);Writeln(p.X,'|',p.Y,'|',user(0,0));
  var inferred:=GraphWPF.Pnt;p:=inferred(5,6);Writeln(p.X,'|',p.Y);
  var add:(Dot,Vector)->Dot:=Dot.Add;p:=add(GraphWPF.Pnt(1,2),Vect(3,4));Writeln(p.X,'|',p.Y);
  var Point:=17;p:=GraphWPF.Point.Subtract(p,Vect(1,2));Writeln(Point,'|',p.X,'|',p.Y);
Window.Close;
end.
