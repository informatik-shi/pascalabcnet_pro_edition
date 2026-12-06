uses GraphWPF;
begin
  var p:=Pnt(3,4);p.Offset(2,-1);Writeln(p.X,'|',p.Y);
  var a:=Point.Add(p,Vect(1,2));Writeln(a.X,'|',a.Y);
  var b:=Point.Subtract(p,Vect(1,2));Writeln(b.X,'|',b.Y);
  var v:=Point.Subtract(p,Pnt(1,2));Writeln(v.X,'|',v.Y);
  var add:(Point,Vector)->Point:=Point.Add;
  var difference:(Point,Point)->Vector:=Point.Subtract;
  var translate:(Point,Vector)->Point:=Point.Subtract;
  a:=add(p,Vect(1,2));v:=difference(p,Pnt(1,2));b:=translate(p,Vect(1,2));
  Writeln(a.X,'|',a.Y,'|',v.X,'|',v.Y,'|',b.X,'|',b.Y);
  var move:(real,real)->():=p.Offset;move(10,20);Writeln(p.X,'|',p.Y);
  var moveInferred:=p.Offset;moveInferred(1,2);Writeln(p.X,'|',p.Y);
  var inferred:=Point.Subtract;b:=inferred(p,Vect(1,2));Writeln(b.X,'|',b.Y);
  p:=Pnt(real.NaN,real.PositiveInfinity);p.Offset(1,2);
  Writeln(real.IsNaN(p.X),'|',real.IsPositiveInfinity(p.Y));
Window.Close;
end.
