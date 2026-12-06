uses GraphWPF;
var current:=Vect(2,3);
function Right:Vector;
begin current:=Vect(90,91);Result:=Vect(5,7);end;
begin
  var factory:(real,real)->Vector:=GraphWPF.Vect;
  var inferred:=Vect;
  var cross:(Vector,Vector)->real:=Vector.CrossProduct;
  var dot:(Vector,Vector)->real:=Vector.Multiply;
  var scale:(Vector,real)->Vector:=Vector.Multiply;
  var scaleLeft:(real,Vector)->Vector:=Vector.Multiply;
  var add:(Vector,Point)->Point:=Vector.Add;
  var angle:=Vector.AngleBetween;
  var a:=factory(3,4);var b:=inferred(-2,5);
  Writeln(a.X,'|',a.Y,'|',b.X,'|',b.Y);
  Writeln(cross(a,b),'|',dot(a,b));
  var s:=scale(a,2);var l:=scaleLeft(2,a);Writeln(s.X,'|',s.Y,'|',l.X,'|',l.Y);
  var p:=add(a,Pnt(10,20));Writeln(p.X,'|',p.Y,'|',Round(angle(a,b),10));
  Writeln(dot(current,Right()),'|',current.X,'|',current.Y);
  var same:(Vector,Vector)->real:=Vector.CrossProduct;Writeln(same=cross);
  Window.Close;
end.
